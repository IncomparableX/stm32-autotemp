#ifndef AUTOTEMP_CONTROL_H
#define AUTOTEMP_CONTROL_H
#include <stdbool.h>
#include <stdint.h>
#include "dht11.h"

enum {
    SET_DEFAULT = 20, SET_MIN = 10, SET_MAX = 45,
    RAMP_STEP_MS = 5, DEBOUNCE_MS = 20, SAMPLE_MS = 2200,
    START_LOW_MS = 20, FAILURE_LIMIT = 3,
    BEEP_MS = 120, REMINDER_MS = 2000
};

typedef enum { WAITING, VALID, SENSOR_ERROR } Reading;
typedef enum { LIGHT_OFF, LIGHT_RED, LIGHT_GREEN, LIGHT_BLUE } StatusLight;
typedef enum { MODE_KEY, UP_KEY, DOWN_KEY } Key;

typedef struct {
    bool manual;
    uint8_t level;             // 手动档位 0~3
    uint8_t set_c;             // 自动模式阈值，单位为摄氏度
    int16_t temp_x10;          // 温度放大 10 倍，保留一位小数
    Reading reading;
    uint8_t failures;          // 连续失败数，到达上限后不再累加
    DhtResult error;           // 最近一帧的错误，成功后清零
} Control;

typedef struct {
    bool raw, stable;
    uint32_t changed_ms;
} Button;

typedef struct {
    uint8_t duty;             // 实际写入定时器的占空比，单位为 %
    bool ramping;
    uint32_t last_step_ms;
} Fan;

typedef struct {
    bool active;
    bool first;
    uint32_t cycle_ms;
} Alarm;

void Control_Key(Control *state, Key key);
void Control_Sample(Control *state, DhtResult result, int16_t temp_x10);
StatusLight Control_Light(const Control *state);
uint8_t Control_Level(const Control *state);
uint8_t Control_Target(const Control *state);
bool Alarm_Output(Alarm *alarm, const Control *state, uint32_t now);
bool Button_Pressed(Button *button, bool high, uint32_t now);
uint8_t Fan_Output(Fan *fan, uint8_t target, uint32_t now);
#endif
