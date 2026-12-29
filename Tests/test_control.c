#include <assert.h>
#include <stdio.h>
#include "control.h"
#include "dht11.h"

static void test_auto(void)
{
    Control s = {.set_c = SET_DEFAULT, .temp_x10 = 400};
    assert(Control_Target(&s) == 0);
    assert(Control_Light(&s) == LIGHT_OFF);
    s.reading = VALID;
    for (int set = SET_MIN; set <= SET_MAX; ++set) {
        s.set_c = set;
        for (int t = -200; t <= 600; ++t) {
            s.temp_x10 = t;
            unsigned expected = t <= set*10 ? 0 : t <= (set+2)*10 ? 45 :
                                t <= (set+5)*10 ? 70 : 100;
            assert(Control_Target(&s) == expected);
            assert(Control_Light(&s) == (t > 10 * set ? LIGHT_RED : LIGHT_GREEN));
        }
    }
    Control_Key(&s, UP_KEY);
    assert(s.set_c == SET_MIN);
    Control_Key(&s, DOWN_KEY);
    assert(s.set_c == SET_MAX);
    s.reading = SENSOR_ERROR;
    assert(Control_Target(&s) == 0);
    assert(Control_Light(&s) == LIGHT_OFF);
    s.reading = VALID;
    assert(Control_Target(&s) == 100);
}

static void test_modes(void)
{
    Control s = {.set_c = SET_DEFAULT, .temp_x10 = SET_DEFAULT * 10 + 1, .reading = VALID};
    Control_Key(&s, MODE_KEY);
    assert(s.manual && !Control_Target(&s));
    assert(Control_Light(&s) == LIGHT_BLUE);
    s.reading = SENSOR_ERROR;
    const int expected[] = {45, 70, 100, 0};
    for (unsigned i = 0; i < 4; ++i) {
        Control_Key(&s, UP_KEY);
        assert(Control_Target(&s) == expected[i]);
        assert(Control_Light(&s) == LIGHT_BLUE);
    }
    Control_Key(&s, DOWN_KEY);
    assert(Control_Target(&s) == 100);
    Control_Key(&s, MODE_KEY);
    assert(!s.manual && !Control_Target(&s) && s.set_c == SET_DEFAULT);
    assert(Control_Light(&s) == LIGHT_OFF);
    s.reading = VALID;
    assert(Control_Target(&s) == 45);
    Control_Key(&s, UP_KEY);
    assert(!Control_Target(&s));
    assert(Control_Light(&s) == LIGHT_GREEN);
    Control_Key(&s, DOWN_KEY);
    assert(Control_Light(&s) == LIGHT_RED);
    assert(Control_Target(&s) == 45);
    Control_Key(&s, MODE_KEY);
    assert(!Control_Target(&s));
}

static void test_timing(void)
{
    Button key = {0};
    assert(!Button_Pressed(&key, true, 5));
    assert(!Button_Pressed(&key, false, 12));
    assert(!Button_Pressed(&key, true, 15));
    assert(!Button_Pressed(&key, true, 34));
    assert(Button_Pressed(&key, true, 35));
    assert(!Button_Pressed(&key, true, 2000));
    assert(!Button_Pressed(&key, false, 2001));
    assert(!Button_Pressed(&key, false, 2022));
    assert(!Button_Pressed(&key, true, UINT32_MAX-9));
    assert(Button_Pressed(&key, true, 10));
}

static void test_ramp(void)
{
    const uint8_t targets[] = {45, 70, 100};
    for (unsigned i = 0; i < sizeof targets / sizeof targets[0]; ++i) {
        Fan f = {0};
        uint8_t target = targets[i];
        uint32_t start = UINT32_MAX - 52U;
        for (uint32_t ms = 0; ms <= 110U * RAMP_STEP_MS; ++ms) {
            uint32_t expected = ms / RAMP_STEP_MS;
            if (expected > target) expected = target;
            assert(Fan_Output(&f, target, start + ms) == expected);
        }
    }

    Fan f = {0};
    assert(Fan_Output(&f, 45, 0) == 0);
    assert(Fan_Output(&f, 0, 1) == 0);
    assert(Fan_Output(&f, 45, 1000) == 0);
    assert(Fan_Output(&f, 45, 2000) == 1); // No jump after a delayed loop.
    assert(Fan_Output(&f, 100, 2000) == 1);
    for (uint32_t i = 1; i <= 69; ++i)
        assert(Fan_Output(&f, 100, 2000 + i * RAMP_STEP_MS) == i + 1);
    uint32_t now = 2000 + 69 * RAMP_STEP_MS;
    assert(Fan_Output(&f, 45, now) == 45);
    assert(Fan_Output(&f, 70, now + 1000) == 45);
    assert(Fan_Output(&f, 70, now + 1000 + RAMP_STEP_MS) == 46);
    assert(Fan_Output(&f, 0, now + 1001 + RAMP_STEP_MS) == 0);
}

static void test_mode_during_ramp(void)
{
    Control s = {.set_c = SET_DEFAULT, .temp_x10 = 190, .reading = VALID};
    Fan f = {0};
    Control_Key(&s, DOWN_KEY);
    assert(s.set_c == 19 && Control_Target(&s) == 0);
    Control_Key(&s, DOWN_KEY);
    assert(s.set_c == 18 && Control_Target(&s) == 45);
    assert(Control_Light(&s) == LIGHT_RED);
    assert(Fan_Output(&f, Control_Target(&s), 0) == 0);
    assert(Fan_Output(&f, Control_Target(&s), RAMP_STEP_MS) == 1);
    Control_Key(&s, MODE_KEY);
    assert(Fan_Output(&f, Control_Target(&s), RAMP_STEP_MS + 1) == 0);
    Control_Key(&s, UP_KEY);
    assert(s.manual && Control_Light(&s) == LIGHT_BLUE && Control_Target(&s) == 45);
    assert(Fan_Output(&f, Control_Target(&s), 1000) == 0);
    assert(Fan_Output(&f, Control_Target(&s), 1000 + RAMP_STEP_MS) == 1);
    Control_Key(&s, MODE_KEY);
    assert(!s.manual && s.set_c == 18 && s.reading == VALID);
    assert(Fan_Output(&f, Control_Target(&s), 1000 + 2 * RAMP_STEP_MS) == 2);
    s.reading = SENSOR_ERROR;
    assert(Fan_Output(&f, Control_Target(&s), 1000 + 3 * RAMP_STEP_MS) == 0);
}

static void test_alarm(void)
{
    Control s = {.set_c = SET_DEFAULT, .temp_x10 = 200, .reading = VALID};
    Alarm alarm = {0};
    uint32_t start = UINT32_MAX - 260;
    assert(!Alarm_Output(&alarm, &s, start - 1));
    // 阈值从 20 降到 19，触发三声。超温期间跨档不能重播。
    Control_Key(&s, DOWN_KEY);
    for (uint32_t t = 0; t <= 20120; ++t) {
        if (t == 200) s.temp_x10 = 235;
        if (t == 9500) s.temp_x10 = 253;
        bool beep = t < 120 || (t >= 240 && t < 360) || (t >= 480 && t < 600) ||
                    (t >= 2000 && t % 2000 < 120);
        assert(Alarm_Output(&alarm, &s, start + t) == beep);
    }
    s.temp_x10 = 190;
    assert(!Alarm_Output(&alarm, &s, 30000));
    s.temp_x10 = 191;
    assert(Alarm_Output(&alarm, &s, 30001));
    Control_Key(&s, MODE_KEY);
    Control_Key(&s, DOWN_KEY);
    assert(Control_Target(&s) == 100 && !Alarm_Output(&alarm, &s, 30002));
    Control_Key(&s, MODE_KEY);
    assert(Alarm_Output(&alarm, &s, 30003));
    s.reading = SENSOR_ERROR;
    assert(!Alarm_Output(&alarm, &s, 30004));
    s.reading = WAITING;
    assert(!Alarm_Output(&alarm, &s, 30005));
    s.reading = VALID;
    assert(Alarm_Output(&alarm, &s, 30006));
    Control_Key(&s, UP_KEY);
    assert(!Alarm_Output(&alarm, &s, 30007));
}

static void test_dht(void)
{
    int16_t t = 0;
    assert(DHT11_Decode((uint8_t[]){53,0,24,4,81}, &t) == DHT_OK && t == 244);
    assert(DHT11_Decode((uint8_t[]){50,0,10,129,189}, &t) == DHT_OK && t == -101);
    assert(DHT11_Decode((uint8_t[]){53,0,24,4,80}, &t) == DHT_CHECKSUM);
    assert(DHT11_Decode((uint8_t[]){53,0,60,1,114}, &t) == DHT_RANGE);
    assert(DHT11_Decode((uint8_t[]){53,0,24,10,87}, &t) == DHT_RANGE);
    assert(t == -101);
}

static void test_dropouts(void)
{
    Control s = {.set_c = 12};
    Alarm a = {0};
    Control_Sample(&s, DHT_RESPONSE, 500);
    assert(s.reading == WAITING && !Control_Target(&s));
    Control_Sample(&s, DHT_OK, 179);
    assert(Control_Target(&s) == 100 && Alarm_Output(&a,&s,0));
    for (unsigned i = 1; i <= 2; ++i) {
        Control_Sample(&s, DHT_PULSE, 0);
        assert(s.reading == VALID && s.temp_x10 == 179 && s.failures == i);
        assert(Control_Target(&s) == 100 && Control_Light(&s) == LIGHT_RED);
        assert(Alarm_Output(&a,&s,i*2000));
        assert(!Alarm_Output(&a,&s,i*2000+240));
    }
    Control_Sample(&s, DHT_OK, 178);
    assert(!s.failures && s.error == DHT_OK && s.temp_x10 == 178);
    for (int i=0; i<300; ++i) Control_Sample(&s,DHT_CHECKSUM,0);
    assert(s.reading == SENSOR_ERROR && s.failures == 3 && s.error == DHT_CHECKSUM);
    assert(!Control_Target(&s) && !Alarm_Output(&a,&s,6000));
    Control_Key(&s, MODE_KEY);
    Control_Key(&s, UP_KEY);
    Control_Sample(&s, DHT_RESPONSE, 0);
    assert(Control_Target(&s) == 45 && Control_Light(&s) == LIGHT_BLUE);
    Control_Sample(&s, DHT_OK, 115);
    assert(s.reading == VALID && !s.failures && Control_Target(&s) == 45);
    Control_Key(&s, MODE_KEY);
    assert(Control_Light(&s) == LIGHT_GREEN && !Control_Target(&s));
}

int main(void)
{
    test_auto();
    test_modes();
    test_timing();
    test_ramp();
    test_mode_during_ramp();
    test_alarm();
    test_dht();
    test_dropouts();
    puts("PASS: 28,836 temperature/threshold combinations, modes, LEDs, PWM ramps, alarms, keys and DHT11.");
    return 0;
}
