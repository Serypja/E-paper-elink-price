#include "usart_echo.h"
#include "stm32f4xx_hal.h"

extern UART_HandleTypeDef huart1;

uint8_t rx_buffer[ECHO_BUFFER_SIZE];
volatile uint8_t rx_ready = 0;

void USART1_Echo_Start(void)
{
    rx_ready = 0;
    HAL_UART_Receive_DMA(&huart1, rx_buffer, ECHO_BUFFER_SIZE);
}

// Callback вызывается, когда DMA полностью заполнил буфер
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) return;

    rx_ready = 1;  // помечаем, что буфер готов к обработке
}

void USART1_Echo_Process(void)
{
    if (rx_ready)
    {
        // Здесь обрабатываем принятые данные
        HAL_UART_Transmit(&huart1, rx_buffer, ECHO_BUFFER_SIZE, HAL_MAX_DELAY);

        rx_ready = 0;

        // Запускаем новый приём по DMA
        HAL_UART_Receive_DMA(&huart1, rx_buffer, ECHO_BUFFER_SIZE);
    }
}
