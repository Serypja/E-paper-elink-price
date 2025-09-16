#ifndef USART_ECHO_H
#define USART_ECHO_H

#include "main.h"

#define ECHO_BUFFER_SIZE 4000

extern uint8_t rx_buffer[ECHO_BUFFER_SIZE];
extern volatile uint8_t rx_ready;

void USART1_Echo_Start(void);
void USART1_Echo_Process(void);

#endif
