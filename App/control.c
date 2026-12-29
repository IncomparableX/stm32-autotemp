#include "control.h"

// VALID 表示仍有可用温度。短暂漏读时保留上次值，按键仍可正常调节。
void Control_Sample(Control *state, DhtResult result, int16_t temp_x10)
{
    state->error = result;
    if (result == DHT_OK) {
        state->temp_x10 = temp_x10;
        state->reading = VALID;
        state->failures = 0;
    } else {
        if (state->failures < FAILURE_LIMIT) ++state->failures;
        if (state->failures >= FAILURE_LIMIT) state->reading = SENSOR_ERROR;
    }
}

// 上电后使用自动模式。切换到手动时先停机，避免沿用上次的高速档。
void Control_Key(Control *state, Key key)
{
    if (key == MODE_KEY) {
        state->manual = !state->manual;
        state->level = 0;
    } else if (state->manual) {
        // KEY1 加一档，KEY2 减一档，四个档位循环。
        state->level = (state->level + (key == UP_KEY ? 1 : 3)) % 4;
    } else if (key == UP_KEY) {
        state->set_c = state->set_c == SET_MAX ? SET_MIN : state->set_c + 1;
    } else {
        state->set_c = state->set_c == SET_MIN ? SET_MAX : state->set_c - 1;
    }
}

// 温差以 0.1℃ 为单位。手动档、自动档共用同一组 PWM 输出。
uint8_t Control_Level(const Control *state)
{
    if (state->manual) return state->level;
    if (state->reading != VALID) return 0;
    int delta = state->temp_x10 - state->set_c * 10;
    if (delta <= 0) return 0;
    if (delta <= 20) return 1;
    if (delta <= 50) return 2;
    return 3;
}

StatusLight Control_Light(const Control *state)
{
    if (state->manual) return LIGHT_BLUE;
    if (state->reading != VALID) return LIGHT_OFF;
    return Control_Level(state) ? LIGHT_RED : LIGHT_GREEN;
}

uint8_t Control_Target(const Control *state)
{
    static const uint8_t duty[] = {0, 45, 70, 100};
    return duty[Control_Level(state)];
}

// 只在进入超温状态时响三声。持续超温时按 REMINDER_MS 提醒，换档不重复报警。
bool Alarm_Output(Alarm *alarm, const Control *state, uint32_t now)
{
    if (Control_Light(state) != LIGHT_RED) {
        alarm->active = false;
        return false;
    }
    if (!alarm->active) {
        alarm->active = true;
        alarm->first = true;
        alarm->cycle_ms = now;
    }
    uint32_t elapsed = now - alarm->cycle_ms;
    if (elapsed >= REMINDER_MS) {
        alarm->first = false;
        alarm->cycle_ms = now;
        elapsed = 0;
    }
    if (!alarm->first) return elapsed < BEEP_MS;
    return elapsed < 5U * BEEP_MS && (elapsed / BEEP_MS) % 2U == 0;
}

// 只在按键稳定按下时产生一次事件，按住不会连续换档。
bool Button_Pressed(Button *button, bool high, uint32_t now)
{
    if (high != button->raw) {
        button->raw = high;
        button->changed_ms = now;
    }
    if (high != button->stable && now - button->changed_ms >= DEBOUNCE_MS) {
        button->stable = high;
        return high;
    }
    return false;
}

// 起转和升档每 5 ms 增加一个百分点。主循环延迟时不补跳，降档和停机立即生效。
uint8_t Fan_Output(Fan *fan, uint8_t target, uint32_t now)
{
    if (target <= fan->duty) {
        fan->duty = target;
        fan->ramping = false;
    } else if (!fan->ramping) {
        fan->ramping = true;
        fan->last_step_ms = now;
    } else if (now - fan->last_step_ms >= RAMP_STEP_MS) {
        fan->last_step_ms = now;
        ++fan->duty;
        fan->ramping = fan->duty < target;
    }
    return fan->duty;
}
