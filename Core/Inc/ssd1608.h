// ssd1608.h
#ifndef SSD1608_H
#define SSD1608_H

#include "main.h"

void EPD_Init(void);
void EPD_Clear(void);
void EPD_DisplayStripesHorz(void);
void EPD_DisplayStripesVert(void);
void EPD_DisplayImage(const uint8_t *image);

#endif
