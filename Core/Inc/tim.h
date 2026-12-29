#ifndef AUTOTEMP_TIM_H
#define AUTOTEMP_TIM_H
#include "main.h"

extern TIM_HandleTypeDef htim3;
void MX_TIM3_Init(void);
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);
#endif
