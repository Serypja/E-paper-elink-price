#include "usart_echo.h"
#include "stm32f4xx_hal.h"

extern UART_HandleTypeDef huart1;

uint8_t rx_buffer[ECHO_BUFFER_SIZE];
uint8_t rx_count = 0;
uint8_t rx_ready = 0;

// Запуск приема
void USART1_Echo_Start(void)
{
    rx_count = 0;
    rx_ready = 0;
    HAL_UART_Receive_IT(&huart1, &rx_buffer[rx_count], 1);
}

// Коллбек HAL по приему
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance != USART1) return;

    rx_count++;

    if(rx_count >= ECHO_BUFFER_SIZE)
    {
        rx_ready = 1;    // массив готов
        rx_count = 0;    // сброс для следующего приема
    }

    // Прием следующего байта
    HAL_UART_Receive_IT(&huart1, &rx_buffer[rx_count], 1);
}

// Вызывать в основном цикле
void USART1_Echo_Process(void)
{
    if(rx_ready)
    {
        HAL_UART_Transmit(&huart1, rx_buffer, ECHO_BUFFER_SIZE, HAL_MAX_DELAY);
        rx_ready = 0;  // сброс
    }
}
