#ifndef AUTOTEMP_DHT11_H
#define AUTOTEMP_DHT11_H
#include <stdint.h>

// 枚举值直接对应 OLED 的 E1～E4。
typedef enum {
    DHT_OK = 0, DHT_RESPONSE = 1, DHT_PULSE = 2,
    DHT_CHECKSUM = 3, DHT_RANGE = 4
} DhtResult;

void DHT11_Start(void);
DhtResult DHT11_Read(int16_t *temp_x10);

// 按配套奥松手册解析，温度小数部分的最高位是负号。
static inline DhtResult DHT11_Decode(const uint8_t data[5], int16_t *temp_x10)
{
    uint8_t sum = (uint8_t)(data[0] + data[1] + data[2] + data[3]);
    uint8_t fraction = data[3] & 0x7f;
    if (sum != data[4]) return DHT_CHECKSUM;
    if (data[0] > 100 || fraction > 9) return DHT_RANGE;
    int16_t value = data[2] * 10 + fraction;
    if (data[3] & 0x80) value = -value;
    if (value < -200 || value > 600) return DHT_RANGE;
    *temp_x10 = value;
    return DHT_OK;
}
#endif
