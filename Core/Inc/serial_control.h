#ifndef SERIAL_CONTROL_H
#define SERIAL_CONTROL_H

#include "main.h"

void SerialControl_Poll(USART_TypeDef *port, uint32_t now);

#endif
