#include "serial_control.h"
#include "haptics.h"

void SerialControl_Poll(USART_TypeDef *port, uint32_t now)
{
  const uint32_t status = port->ISR;
  if (status & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE))
  {
    port->RQR = USART_RQR_RXFRQ;
    port->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
    Haptics_Command('X', now);
    return;
  }

  if (!(status & USART_ISR_RXNE))
  {
    return;
  }

  const uint8_t command = (uint8_t)port->RDR;
  if (command == '?')
  {
    if (port->ISR & USART_ISR_TXE)
    {
      port->TDR = 'K';
    }
    return;
  }

  Haptics_Command(command, now);
}
