#include "oled_ui.h"
#include "oled_zh.h"
#include <string.h>

// 5×7 列式字模，温度数字放大三倍。用字符 * 表示摄氏度的圆圈。
static const uint8_t font['Z' + 1][5] = {
    ['%']={0x63,0x13,0x08,0x64,0x63}, ['*']={0x02,0x05,0x02,0,0},
    ['-']={8,8,8,8,8},                ['.']={0,0x60,0x60,0,0},
    ['0']={0x3E,0x41,0x41,0x41,0x3E}, ['1']={0,0x42,0x7F,0x40,0},
    ['2']={0x42,0x61,0x51,0x49,0x46}, ['3']={0x22,0x41,0x49,0x49,0x36},
    ['4']={0x18,0x14,0x12,0x7F,0x10}, ['5']={0x27,0x45,0x45,0x45,0x39},
    ['6']={0x3E,0x49,0x49,0x49,0x32}, ['7']={0x01,0x71,0x09,0x05,0x03},
    ['8']={0x36,0x49,0x49,0x49,0x36}, ['9']={0x26,0x49,0x49,0x49,0x3E},
    ['S']={0x46,0x49,0x49,0x49,0x31}, ['T']={1,1,0x7F,1,1},
    ['M']={0x7F,2,4,2,0x7F}, ['F']={0x7F,9,9,9,1},
    ['C']={0x3E,0x41,0x41,0x41,0x22},
    ['E']={0x7F,0x49,0x49,0x49,0x41},
};

// 三帧四叶风扇图标，列低位对应上方像素。
static const uint16_t rotor[3][16] = {
    {0x0380,0x0F80,0x0F80,0x0F00,0x0F3E,0x0F7E,0x07FF,0xE27F,0xFE47,0xFFE0,0x7EF0,0x7CF0,0x00F0,0x01F0,0x01F0,0x01C0},
    {0x00C0,0x01F0,0x03F0,0x03F0,0x73C0,0x7180,0xF99C,0xFE7E,0x7E7F,0x399F,0x018E,0x03CE,0x0FC0,0x0FC0,0x0F80,0x0300},
    {0x0000,0x0810,0x1C78,0x3CFC,0x7CFE,0x3CFC,0x3FC0,0x1E40,0x0278,0x03FC,0x3F3C,0x7F3E,0x3F3C,0x1E38,0x0810,0x0000},
};

static void rect(Screen f, unsigned x, unsigned y, unsigned w, unsigned h)
{
    for (unsigned j = y; j < y+h; ++j)
        for (unsigned i = x; i < x+w; ++i)
            f[j/8][i] |= 1U << (j%8);
}

// 中文固定占两页，每页 8 行。标题栏和右侧设定区按页对齐。
static void word(Screen f, unsigned page, unsigned x, const uint8_t *ids, unsigned n)
{
    for (unsigned i = 0; i < n; ++i, x += 16) {
        const uint8_t *g = zh_font[ids[i]];
        memcpy(&f[page][x], g, 16);
        memcpy(&f[page+1][x], g+16, 16);
    }
}
#define WORD(page,x,id) word(f,page,x,zh_##id,sizeof(zh_##id))

static void glyph(Screen f, unsigned x, unsigned y, char ch, unsigned scale)
{
    for (unsigned col = 0; col < 5; ++col) {
        uint8_t bits = font[(unsigned char)ch][col];
        for (unsigned row = 0; row < 7; ++row)
            if (bits & (1U << row)) rect(f, x+col*scale, y+row*scale, scale, scale);
    }
}

static void unit(Screen f, unsigned x, unsigned y)
{
    glyph(f, x, y, '*', 2);
    glyph(f, x+8, y, 'C', 2);
}

void UI_Welcome(Screen f, unsigned step)
{
    memset(f, 0, sizeof(Screen));
    WORD(0,16,college);
    rect(f,0,8,11,1);
    rect(f,117,8,11,1);
    WORD(3,0,title);
    static const char chip[] = "STM32F103C8T6";
    for (unsigned i = 0; chip[i]; ++i) glyph(f, 19+7*i, 45, chip[i], 1);
    for (unsigned i = 0; i < 20; ++i)
        rect(f, 5+6*i, i <= step ? 57 : 59, 4, i <= step ? 4 : 1);
}

static void temperature(Screen f, int temp)
{
    // 最宽的 -20.0°C 占 85 列。小数点单独绘制，便于远看。
    unsigned v = temp < 0 ? -temp : temp;
    unsigned width = 58 + (v >= 100 ? 17 : 0) + (temp < 0 ? 10 : 0);
    unsigned x = (86-width)/2;
    if (temp < 0) { rect(f,x,30,8,3); x += 10; }
    if (v >= 100) { glyph(f,x,21,'0'+v/100,3); x += 17; }
    glyph(f,x,21,'0'+v/10%10,3);
    rect(f,x+17,38,4,4);
    glyph(f,x+23,21,'0'+v%10,3);
    unit(f,x+40,21);
}

static void status_icon(Screen f, bool alarm, bool manual)
{
    // 铃铛、手动调节滑杆和对勾。
    static const uint16_t bell[] = {0x1800,0x1C00,0x13F0,0x1018,0x100C,0x5004,0xD007,
                                     0xD007,0x5004,0x100C,0x1018,0x13F0,0x1C00,0x1800};
    for (unsigned i = 0; i < 14; ++i) {
        uint16_t v;
        if (alarm) v = bell[i];
        else if (manual) v = 0x0848 | ((i>=2 && i<=4) ? 0x001C :
                                       (i>=9 && i<=11) ? 0x00E0 :
                                       (i>=5 && i<=7) ? 0x1C00 : 0);
        else v = 7U << (i < 5 ? 6+i : 16-i);
        f[0][44+i] = (uint8_t)v;
        f[1][44+i] = (uint8_t)(v >> 8);
    }
}

void UI_Main(Screen f, const Control *s)
{
    memset(f, 0, sizeof(Screen));
    if (s->manual) WORD(0,4,manual);
    else WORD(0,4,auto);
    for (unsigned x = 0; x < 40; ++x) {
        f[0][x] ^= (x == 0 || x == 39) ? 0xFC : 0xFF;
        f[1][x] ^= (x == 0 || x == 39) ? 0x3F : 0xFF;
    }
    if (s->reading == SENSOR_ERROR) {
        WORD(0,64,error);
        rect(f,49,2,3,8);
        rect(f,49,12,3,3);
    } else if (s->manual) {
        static const uint8_t *const labels[] = {zh_stop,zh_low,zh_mid,zh_high};
        word(f,0,64,labels[s->level],4);
        status_icon(f,false,true);
    } else if (s->reading == WAITING) {
        WORD(0,64,wait);
        rect(f,49,2,3,8);
        rect(f,49,12,3,3);
    } else {
        bool hot = Control_Light(s) == LIGHT_RED;
        if (hot) WORD(0,64,hot);
        else WORD(0,64,normal);
        status_icon(f,hot,false);
    }

    // 临时漏读在图标区标明原因。连续第二次加下划线，第三次改为大号故障码。
    if (s->error != DHT_OK && s->reading != SENSOR_ERROR) {
        memset(&f[0][40], 0, 24);
        memset(&f[1][40], 0, 24);
        glyph(f,41,0,'E',2);
        glyph(f,53,0,'0'+s->error,2);
        if (s->failures >= 2) rect(f,41,15,22,1);
    }
    if (s->reading == VALID) temperature(f,s->temp_x10);
    else if (s->reading == SENSOR_ERROR && s->error != DHT_OK) {
        glyph(f,26,21,'E',3);
        glyph(f,45,21,'0'+s->error,3);
    }
    else if (s->manual) WORD(3,10,wait);
    else rect(f,25,30,30,3);
    rect(f,87,19,1,26);
    if (s->manual) {
        WORD(2,92,level);
        glyph(f,94,33,'0'+s->level,2);
        WORD(4,108,gear);
    } else {
        WORD(2,92,set);
        glyph(f,90,33,'0'+s->set_c/10,2);
        glyph(f,102,33,'0'+s->set_c%10,2);
        glyph(f,114,34,'*',1);
        glyph(f,119,34,'C',1);
    }
    // 右栏下移一行像素，让阈值和顶部状态文字留出间距。
    for (unsigned x = 90; x < 128; ++x) {
        for (int page = 5; page >= 2; --page) {
            uint8_t carry = page == 2 ? 0 : (f[page-1][x] >> 7);
            f[page][x] = (uint8_t)((f[page][x] << 1) | carry);
        }
    }
    unsigned duty = Control_Target(s);
    if (duty == 100) glyph(f,82,50,'1',2);
    if (duty >= 10) glyph(f,94,50,'0'+duty/10%10,2);
    glyph(f,106,50,'0'+duty%10,2);
    glyph(f,118,50,'%',2);
}

void UI_Fan(Screen f, unsigned phase, uint8_t duty)
{
    // 右侧数字是目标值，分段条跟随软启动后的 PWM。
    for (unsigned i = 0; i < 16; ++i) {
        uint16_t v = rotor[phase][i];
        f[6][i] = (uint8_t)v;
        f[7][i] = (uint8_t)(v >> 8);
    }
    for (unsigned i = 0; i < 20; ++i) {
        bool filled = duty >= (i+1)*5;
        for (unsigned x = 20 + i*3; x < 22 + i*3; ++x) {
            f[6][x] = filled ? 0xF0 : 0;
            f[7][x] = filled ? 0x1F : 0x10;
        }
    }
}
