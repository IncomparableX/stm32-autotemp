#ifndef AUTOTEMP_OLED_H
#define AUTOTEMP_OLED_H
#include "control.h"

void OLED_Welcome(uint32_t elapsed_ms);
void OLED_Animate(uint32_t now, uint8_t duty);
void OLED_Update(const Control *state);
void OLED_Task(uint32_t now);
#endif
