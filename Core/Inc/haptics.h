#ifndef HAPTICS_H
#define HAPTICS_H

#include <stdint.h>

enum { HAPTICS_MOTOR_COUNT = 8, HAPTICS_PWM_COUNTS = 1000 };

void Haptics_Command(uint8_t command, uint32_t now);
void Haptics_Render(uint32_t now, uint16_t duty[HAPTICS_MOTOR_COUNT]);

#endif
