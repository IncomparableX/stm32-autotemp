// 主机测试。用 1 us 分辨率的波形替代 GPIO，直接运行固件的收帧逻辑。
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define AUTOTEMP_TIMING_H
#define DHT11_Pin (1U << 12)
#define DHT11_GPIO_Port (&port)
#define SystemCoreClock 72000000U
#define DWT clock_step()
static struct { uint32_t BRR, BSRR, IDR; } port;
typedef struct { uint32_t CYCCNT; } Clock;
static Clock timer;
static uint8_t wave[6000];
static unsigned us;

static Clock *clock_step(void)
{
    assert(us < sizeof wave);
    port.IDR = wave[us++] ? DHT11_Pin : 0;
    timer.CYCCNT += 72;
    return &timer;
}

#include "../App/dht11.c"

static void frame(const uint8_t bytes[5])
{
    memset(wave, 0, sizeof wave);
    memset(wave, 1, 30);
    memset(wave+110, 1, 80);
    unsigned pos = 190;
    for (unsigned bit=0; bit<40; ++bit) {
        pos += 50;
        unsigned width = bytes[bit/8] & (0x80U >> (bit%8)) ? 71 : 24;
        memset(wave+pos, 1, width);
        pos += width;
    }
    memset(wave+pos+50, 1, sizeof wave-pos-50);
}

static void check(DhtResult expected)
{
    us = 0;
    timer.CYCCNT = UINT32_MAX - 18000U;
    int16_t temp = -123;
    DHT11_Start();
    assert(port.BRR == DHT11_Pin);
    assert(DHT11_Read(&temp) == expected);
    assert(port.BSRR == DHT11_Pin);
    assert(temp == (expected == DHT_OK ? 179 : -123));
}

int main(void)
{
    frame((uint8_t[]){50,0,17,9,76});
    check(DHT_OK);
    wave[210] = wave[211] = 1; // 低电平中的短毛刺
    wave[252] = wave[253] = 0; // 高电平中的短毛刺
    check(DHT_OK);
    memset(wave+800, 0, sizeof wave-800);
    check(DHT_PULSE);
    memset(wave, 1, sizeof wave);
    check(DHT_RESPONSE);
    memset(wave, 0, sizeof wave);
    check(DHT_RESPONSE);
    frame((uint8_t[]){50,0,17,9,77});
    check(DHT_CHECKSUM);
    frame((uint8_t[]){50,0,17,10,77});
    check(DHT_RANGE);
    puts("PASS: DHT11 frames, glitches, counter wrap, E1-E4.");
    return 0;
}
