#ifndef AUTOTEMP_OLED_UI_H
#define AUTOTEMP_OLED_UI_H
#include "control.h"

typedef uint8_t Screen[8][128];
void UI_Welcome(Screen frame, unsigned step);
void UI_Main(Screen frame, const Control *state);
void UI_Fan(Screen frame, unsigned phase, uint8_t duty);
#endif
