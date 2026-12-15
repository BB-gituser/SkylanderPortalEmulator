#ifndef UI_DISPLAY_H
#define UI_DISPLAY_H

#define TFT_SPI             spi1
#define TFT_SPI_BAUD        (8 * 1000 * 1000)
#define TFT_PIN_SCK         14
#define TFT_PIN_MOSI        15

// LCD TFT
#define SCREEN_W            160
#define SCREEN_H            128
#define CHAR_W              6
#define CHAR_H              8
#define COLS                (SCREEN_W / CHAR_W) * 7 / 8


void init_display();

void setScreenColor(uint64_t color);

void _drawText(uint8_t x, uint8_t y, const char *_text, uint16_t color, uint16_t bg, uint8_t size);

#include "ff.h"
FRESULT bmpDraw(uint16_t x, uint16_t y, const char *filename);

// infos

void show_info(const char* title, const char* content, uint16_t color);


// progress bar

typedef struct ProgressBar {
    uint8_t x;
    uint8_t y;
    uint8_t w;
    uint8_t h;
    int max;
    int val;
    uint16_t colorIn;
    uint16_t colorOut;
} ProgressBar;

ProgressBar initProgressBar(uint8_t x, uint8_t y, uint8_t w, uint8_t h, int max, uint16_t colorIn, uint16_t colorOut);

void updateProgressBar(ProgressBar *progressbar, int new_value);

void drawProgressBar(ProgressBar progressbar);





// utils

uint16_t rgb888_to_rgb565(uint8_t r, uint8_t g, uint8_t b);

#endif // UI_DISPLAY_H