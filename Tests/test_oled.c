#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "oled_ui.h"

static Screen screen;

static void test_errors(void)
{
    for (int manual=0; manual<=1; ++manual) {
        Control s = {.set_c=12, .manual=manual, .level=2};
        Screen good, first;
        Control_Sample(&s,DHT_OK,179);
        UI_Main(good,&s);
        for (int e=DHT_RESPONSE; e<=DHT_RANGE; ++e) {
            Control_Sample(&s,e,0);
            UI_Main(first,&s);
            assert(memcmp(first,good,256)!=0);
            assert(memcmp(first[2],good[2],6*128)==0);
            Control_Sample(&s,e,0);
            UI_Main(screen,&s);
            assert(memcmp(first,screen,256)!=0 && screen[1][41] & 0x80);
            Control_Sample(&s,e,0);
            UI_Main(screen,&s);
            assert(memcmp(screen[2],good[2],4*128)!=0);
            assert(Control_Target(&s)==(manual ? 70 : 0));
            Control_Sample(&s,DHT_OK,179);
            UI_Main(screen,&s);
            assert(memcmp(good,screen,sizeof screen)==0);
        }
    }
}

static void snapshot(FILE *out, Control s)
{
    UI_Main(screen, &s);
    UI_Fan(screen, 1, Control_Target(&s));
    fwrite(screen, sizeof screen, 1, out);
}

int main(int argc, char **argv)
{
    test_errors();
    Control s = {.set_c=SET_DEFAULT, .temp_x10=190, .reading=VALID};
    Screen initial;
    UI_Welcome(initial,0);
    UI_Welcome(screen,19);
    assert(memcmp(initial, screen, sizeof screen) != 0);
    UI_Main(initial, &s);
    for (int t=-200; t<=600; ++t) {
        s.temp_x10 = t;
        UI_Main(screen,&s);
        Screen before;
        memcpy(before, screen, sizeof screen);
        for (unsigned phase=0; phase<3; ++phase) {
            UI_Fan(screen, phase, Control_Target(&s));
            assert(memcmp(before,screen,6*128)==0);
        }
        if (t>200) assert(memcmp(initial,screen,2*128)!=0);
    }
    s.temp_x10 = 190;
    UI_Main(screen,&s);
    assert(memcmp(screen,initial,sizeof screen)==0);
    if (argc == 2) {
        FILE *out = fopen(argv[1],"wb");
        assert(out);
        UI_Welcome(screen,13);
        fwrite(screen, sizeof screen, 1, out);
        snapshot(out,s);
        s.temp_x10=243; snapshot(out,s);
        s.manual=true; s.level=3; snapshot(out,s);
        s.temp_x10=-200; s.level=1; snapshot(out,s);
        s.reading=SENSOR_ERROR; s.manual=false; snapshot(out,s);
        s.reading=WAITING; snapshot(out,s);
        s.reading=VALID; s.temp_x10=2; s.manual=true; s.level=0; snapshot(out,s);
        fclose(out);
    }
    puts("PASS: OLED status, full temperature range, animation and redraw.");
    return 0;
}

