#include "ssd1608.h"
#include "spi.h"
#include "stm32f4xx_hal.h"

extern SPI_HandleTypeDef hspi1;

// --- Пины
#define EPD_CS_HIGH()  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET)
#define EPD_CS_LOW()   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET)
#define EPD_DC_HIGH()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET)
#define EPD_DC_LOW()   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET)
#define EPD_RST_HIGH() HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET)
#define EPD_RST_LOW()  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET)
#define EPD_IS_BUSY()  (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3) == GPIO_PIN_SET)

// Размеры дисплея
#define EPD_WIDTH  128
#define EPD_HEIGHT 250
#define EPD_BYTES_PER_LINE (EPD_WIDTH / 8)

static void EPD_SendCommand(uint8_t cmd) {
    EPD_DC_LOW();
    EPD_CS_LOW();
    HAL_SPI_Transmit(&hspi1, &cmd, 1, HAL_MAX_DELAY);
    EPD_CS_HIGH();
}

static void EPD_SendData(uint8_t data) {
    EPD_DC_HIGH();
    EPD_CS_LOW();
    HAL_SPI_Transmit(&hspi1, &data, 1, HAL_MAX_DELAY);
    EPD_CS_HIGH();
}

static void EPD_WaitBusy(void) {
    uint32_t timeout = 1000; // Таймаут, например, 1000 мс
    uint32_t start_time = HAL_GetTick();
    while (EPD_IS_BUSY()) {
        if (HAL_GetTick() - start_time > timeout) {
            // Обработка ошибки: таймаут ожидания
            break;
        }
        HAL_Delay(1);
    }
}

void EPD_Init() {
    // RESET
    EPD_RST_LOW();
    HAL_Delay(10);
    EPD_RST_HIGH();
    HAL_Delay(10);
    EPD_WaitBusy();

    EPD_SendCommand(0x12); // SWRESET
    EPD_WaitBusy();

    // Driver output control
    EPD_SendCommand(0x01);
    EPD_SendData(0xF9); // 0x00F9 = 249 (Y max)
    EPD_SendData(0x00);
    EPD_SendData(0x00);

    // Set Ram X address start/end
    EPD_SendCommand(0x44);
    EPD_SendData(0x00);        // x start
    EPD_SendData(EPD_BYTES_PER_LINE - 1); // x end = 15

    // Set Ram Y address start/end
    EPD_SendCommand(0x45);
    EPD_SendData(0x00);        // y start low byte
    EPD_SendData(0x00);        // y start high byte
    EPD_SendData(0xF9);        // y end low byte (249 = 0xF9)
    EPD_SendData(0x00);        // y end high byte

    // Data entry mode
    EPD_SendCommand(0x11);
    EPD_SendData(0x03); // X+, Y+

    // Set RAM X/Y counters to 0
    EPD_SendCommand(0x4E);
    EPD_SendData(0x00);
    EPD_SendCommand(0x4F);
    EPD_SendData(0x00);
    EPD_SendData(0x00);
    EPD_WaitBusy();

    // VCOM
    EPD_SendCommand(0x2C);
    EPD_SendData(0x3C);

    EPD_Clear();
}

void EPD_Clear() {
    uint32_t size = EPD_BYTES_PER_LINE * EPD_HEIGHT;

    // Сброс адресных указателей
    EPD_SendCommand(0x4E); EPD_SendData(0x00);
    EPD_SendCommand(0x4F); EPD_SendData(0x00); EPD_SendData(0x00);
    EPD_WaitBusy();

    EPD_SendCommand(0x24); // Write RAM
    for (uint32_t i = 0; i < size; i++) {
        EPD_SendData(0xFF); // белый
    }

    // Trigger update
    EPD_SendCommand(0x22);
    EPD_SendData(0xF7);
    EPD_SendCommand(0x20);
    EPD_WaitBusy();
}

void EPD_DisplayStripesHorz(void) {
    // Устанавливаем начальный адрес
    EPD_SendCommand(0x4E); EPD_SendData(0x00);
    EPD_SendCommand(0x4F); EPD_SendData(0x00); EPD_SendData(0x00);

    // Входим в режим записи RAM
    EPD_SendCommand(0x24);

    // Записываем все данные
    for (uint16_t y = 0; y < EPD_HEIGHT; y++) {
        uint8_t pattern = ((y / 2) % 2 == 0) ? 0x00 : 0xFF;

        // Записываем одну строку
        for (uint16_t bx = 0; bx < EPD_BYTES_PER_LINE; bx++) {
            EPD_SendData(pattern);
        }
    }

    // Обновление экрана
    EPD_SendCommand(0x22);
    EPD_SendData(0xF7);
    EPD_SendCommand(0x20);
    EPD_WaitBusy();
}

void EPD_DisplayStripesVert(void) {
    // Сброс счетчиков
    EPD_SendCommand(0x4E); EPD_SendData(0x00);
    EPD_SendCommand(0x4F); EPD_SendData(0x00); EPD_SendData(0x00);
    EPD_WaitBusy();

    EPD_SendCommand(0x24); // Write RAM

    for (uint16_t y = 0; y < EPD_HEIGHT; y++) {
        for (uint16_t bx = 0; bx < EPD_BYTES_PER_LINE; bx++) {
            uint8_t pattern = 0;

            for (uint8_t bit = 0; bit < 8; bit++) {
                uint16_t x = bx * 8 + bit;
                // вертикальные полосы каждые 2 пикселя по X
                if ((x / 2) % 2 == 0) {
                    pattern |= (1 << (7 - bit));
                }
            }
            EPD_SendData(pattern);
        }
    }

    // Обновление экрана
    EPD_SendCommand(0x22);
    EPD_SendData(0xF7);
    EPD_SendCommand(0x20);
    EPD_WaitBusy();
}

void EPD_DisplayImage(const uint8_t *image) {
    uint32_t size = EPD_BYTES_PER_LINE * EPD_HEIGHT;

    // Сброс адресных указателей
    EPD_SendCommand(0x4E); EPD_SendData(0x00);
    EPD_SendCommand(0x4F); EPD_SendData(0x00); EPD_SendData(0x00);
    EPD_WaitBusy();

    EPD_SendCommand(0x24); // Write RAM
    for (uint32_t i = 0; i < size; i++) {
        EPD_SendData(image[i]);
    }

    // Trigger update
    EPD_SendCommand(0x22);
    EPD_SendData(0xF7);
    EPD_SendCommand(0x20);
    EPD_WaitBusy();
}
