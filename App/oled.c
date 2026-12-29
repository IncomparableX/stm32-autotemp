#include "oled.h"
#include "oled_ui.h"
#include <string.h>
#include "timing.h"

// SSD1306 128×64，软件 I²C。每页分为四个 32 字节区块。
// 每次只发送一个变化的区块，避免长时间阻塞按键和调速。
static Screen frame, sent;
static uint32_t pending;
static unsigned next_block;
static uint8_t address;
static uint32_t retry_ms = 100;

static void scl(bool high)
{
    if (high) OLED_SCL_GPIO_Port->BSRR = OLED_SCL_Pin;
    else OLED_SCL_GPIO_Port->BRR = OLED_SCL_Pin;
    DelayUs(3);
}

static void sda(bool high)
{
    if (high) OLED_SDA_GPIO_Port->BSRR = OLED_SDA_Pin;
    else OLED_SDA_GPIO_Port->BRR = OLED_SDA_Pin;
    DelayUs(1);
}

static bool write_byte(uint8_t value)
{
    for (unsigned i = 0; i < 8; ++i) {
        sda((value & 0x80) != 0);
        scl(true);
        scl(false);
        value <<= 1;
    }
    sda(true);
    scl(true);
    bool ack = (OLED_SDA_GPIO_Port->IDR & OLED_SDA_Pin) == 0;
    scl(false);
    return ack;
}

static bool send(uint8_t type, const uint8_t *bytes, unsigned count)
{
    sda(true);
    scl(true);
    if (!(OLED_SDA_GPIO_Port->IDR & OLED_SDA_Pin) ||
        !(OLED_SCL_GPIO_Port->IDR & OLED_SCL_Pin)) return false;
    sda(false);
    scl(false);
    bool ok = write_byte(address << 1) && write_byte(type);
    for (unsigned i = 0; ok && i < count; ++i) ok = write_byte(bytes[i]);
    sda(false);
    scl(true);
    sda(true);
    return ok;
}

static bool init_display(void)
{
    static const uint8_t init[] = {
        0xAE, 0xD5, 0x80, 0xA8, 0x3F, 0xD3, 0x00, 0x40,
        0x8D, 0x14, 0x20, 0x02, 0xA1, 0xC8, 0xDA, 0x12,
        0x81, 0x8F, 0xD9, 0xF1, 0xDB, 0x40, 0xA4, 0xA6, 0x2E, 0xAF
    };
    // MCU 单独复位时，释放上次可能未结束的传输。
    sda(true);
    for (unsigned i = 0; i < 9; ++i) {
        scl(false);
        scl(true);
    }
    scl(false);
    sda(false);
    scl(true);
    sda(true);
    for (address = 0x3C; address <= 0x3D; ++address) {
        if (send(0, init, sizeof(init))) return true;
    }
    address = 0;
    return false;
}

void OLED_Task(uint32_t now)
{
    if (!address) {
        if ((int32_t)(now - retry_ms) < 0) return;
        retry_ms = now + 1000;
        if (!init_display()) return;
        pending = UINT32_MAX;
    }
    for (unsigned n = 0; n < 32; ++n) {
        unsigned block = next_block;
        next_block = (next_block + 1U) % 32U;
        unsigned page = block / 4, x = (block % 4) * 32;
        uint32_t mask = 1UL << block;
        const uint8_t *data = &frame[page][x];
        uint8_t *old = &sent[page][x];
        if (!(pending & mask) && memcmp(data, old, 32) == 0) continue;
        uint8_t pos[] = {(uint8_t)(0xB0 + page), 0, (uint8_t)(0x10 + (x >> 4))};
        if (send(0, pos, sizeof(pos)) && send(0x40, data, 32)) {
            memcpy(old, data, 32);
            pending &= ~mask;
        } else {
            address = 0;
            retry_ms = now + 1000;
        }
        break;
    }
}

void OLED_Welcome(uint32_t elapsed_ms)
{
    static unsigned previous = UINT32_MAX;
    unsigned step = elapsed_ms * 20U / SAMPLE_MS;
    if (step != previous) {
        UI_Welcome(frame, step);
        previous = step;
    }
}

static unsigned phase;
static uint32_t last_turn;
static uint8_t last_duty;

void OLED_Update(const Control *state)
{
    UI_Main(frame, state);
    UI_Fan(frame, phase, last_duty);
}

void OLED_Animate(uint32_t now, uint8_t duty)
{
    // 图标示意 PWM 输出，不能用于测量转速。
    bool turn = duty && now - last_turn >= 210U - duty;
    if (turn) {
        phase = (phase + 1) % 3;
        last_turn = now;
    }
    if (turn || last_duty != duty) {
        UI_Fan(frame, phase, duty);
        last_duty = duty;
    }
}
