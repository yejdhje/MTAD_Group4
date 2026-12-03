#ifndef MOTOR_OUTPUT_H
#define MOTOR_OUTPUT_H

#include "main.h"
#include "haptics.h"

void MotorOutput_ConfigureTimer(TIM_HandleTypeDef *timer);
void MotorOutput_Start(TIM_HandleTypeDef *backTimer, TIM_HandleTypeDef *armTimer);
void MotorOutput_Apply(const uint16_t duty[HAPTICS_MOTOR_COUNT]);

#endif
