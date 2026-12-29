#include "app.h"
#include "control.h"
#include "dht11.h"
#include "oled.h"
#include "tim.h"
#include "timing.h"

static Control state = {.set_c = SET_DEFAULT};
static Button mode, up, down;
static Fan fan;
static Alarm alarm;
static bool welcome;
static uint32_t last_sample;
static bool sampling;

// 核心板三灯共阳，低电平点亮。BSRR 只修改 PA1~PA3，不影响电机控制脚。
static void light_write(StatusLight light)
{
    const uint32_t all = LED_RED_Pin | LED_GREEN_Pin | LED_BLUE_Pin;
    uint32_t on = 0;
    switch (light) {
        case LIGHT_RED:   on = LED_RED_Pin;   break;
        case LIGHT_GREEN: on = LED_GREEN_Pin; break;
        case LIGHT_BLUE:  on = LED_BLUE_Pin;  break;
        case LIGHT_OFF:   break;
    }
    GPIOA->BSRR = (all & ~on) | (on << 16);
}

static void motor_write(uint8_t duty)
{
    static uint8_t previous = 255;
    if (previous == duty) return;
    previous = duty;

    if (duty == 0) {
        HAL_GPIO_WritePin(STBY_GPIO_Port, STBY_Pin, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_RESET);
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, 0);
        return;
    }
    HAL_GPIO_WritePin(AIN2_GPIO_Port, AIN2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(AIN1_GPIO_Port, AIN1_Pin, GPIO_PIN_SET);
    uint32_t period = __HAL_TIM_GET_AUTORELOAD(&htim3) + 1U;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, period * duty / 100U);
    HAL_GPIO_WritePin(STBY_GPIO_Port, STBY_Pin, GPIO_PIN_SET);
}

void App_Init(void)
{
    Timing_Init();
    motor_write(0);
    if (HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3) != HAL_OK) Error_Handler();
    light_write(Control_Light(&state));
    last_sample = HAL_GetTick();
    welcome = true;
    OLED_Welcome(0);
}

void App_Run(void)
{
    uint32_t now = HAL_GetTick();
    bool change_mode = Button_Pressed(&mode, HAL_GPIO_ReadPin(KEY_MODE_GPIO_Port, KEY_MODE_Pin), now);
    bool increase = Button_Pressed(&up, HAL_GPIO_ReadPin(KEY_UP_GPIO_Port, KEY_UP_Pin), now);
    bool decrease = Button_Pressed(&down, HAL_GPIO_ReadPin(KEY_DOWN_GPIO_Port, KEY_DOWN_Pin), now);
    bool refresh = false;

    if (change_mode) {
        Control_Key(&state, MODE_KEY);
        refresh = true;
    } else if (increase != decrease) {
        Control_Key(&state, increase ? UP_KEY : DOWN_KEY);
        refresh = true;
    }

    // 启动低电平期间继续处理按键、调速和报警，只在收帧时短暂轮询。
    if (!sampling && now - last_sample >= SAMPLE_MS) {
        DHT11_Start();
        last_sample = now;
        sampling = true;
    } else if (sampling && now - last_sample >= START_LOW_MS) {
        int16_t temp = 0;
        DhtResult result = DHT11_Read(&temp);
        Control_Sample(&state, result, temp);
        sampling = false;
        now = HAL_GetTick();
        refresh = true;
    }
    motor_write(Fan_Output(&fan, Control_Target(&state), now));
    static bool sounding;
    bool beep = Alarm_Output(&alarm, &state, now);
    if (beep != sounding) {
        HAL_GPIO_WritePin(BEEP_GPIO_Port, BEEP_Pin, beep ? GPIO_PIN_SET : GPIO_PIN_RESET);
        sounding = beep;
    }

    // 欢迎页与 DHT11 首次等待共用时间。操作任意按键可立即进入主界面。
    if (refresh) {
        welcome = false;
        light_write(Control_Light(&state));
        OLED_Update(&state);
    }
    if (welcome) OLED_Welcome(sampling ? SAMPLE_MS - 1U : now - last_sample);
    else OLED_Animate(now, fan.duty);
    OLED_Task(now);
    __WFI();
}
