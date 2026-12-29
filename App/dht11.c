#include "dht11.h"
#include "timing.h"
#include <stdbool.h>
#include <stddef.h>

// 开漏输出写 1 即释放总线，由模块自带的 10 kΩ 电阻上拉。
// 记录首次匹配的时刻，电平稳定 3 us 才认作边沿。毛刺不会重置总超时。
static bool wait_level(bool high, uint32_t timeout_us, uint32_t *edge)
{
    const uint32_t ticks = SystemCoreClock / 1000000U;
    const uint32_t start = DWT->CYCCNT;
    uint32_t candidate = 0;
    bool matching = false;
    for (;;) {
        bool level = (DHT11_GPIO_Port->IDR & DHT11_Pin) != 0;
        uint32_t now = DWT->CYCCNT;
        if (now - start >= timeout_us * ticks) return false;
        if (level != high) {
            matching = false;
        } else if (!matching) {
            matching = true;
            candidate = now;
        } else if (now - candidate >= 3U * ticks) {
            if (edge) *edge = candidate;
            return true;
        }
    }
}

void DHT11_Start(void)
{
    DHT11_GPIO_Port->BRR = DHT11_Pin;
}

DhtResult DHT11_Read(int16_t *temp_x10)
{
    uint8_t data[5] = {0};
    DHT11_GPIO_Port->BSRR = DHT11_Pin;

    // 起始释放、传感器应答低电平、应答高电平、首个数据位。
    if (!wait_level(true, 20, NULL) || !wait_level(false, 80, NULL) ||
        !wait_level(true, 120, NULL) || !wait_level(false, 120, NULL)) return DHT_RESPONSE;

    uint32_t ticks_per_us = SystemCoreClock / 1000000U;
    for (unsigned bit = 0; bit < 40; ++bit) {
        uint32_t rise, fall;
        if (!wait_level(true, 90, &rise) || !wait_level(false, 105, &fall)) return DHT_PULSE;
        uint32_t width = (fall - rise) / ticks_per_us;
        // 0 的高电平约 24 us，1 约 71 us。
        if (width < 10 || width > 95) return DHT_PULSE;
        data[bit / 8] = (uint8_t)((data[bit / 8] << 1) | (width > 45));
    }
    return DHT11_Decode(data, temp_x10);
}
