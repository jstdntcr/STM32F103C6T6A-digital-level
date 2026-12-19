#include "oled.h"
#include "i2c1.h"
#include "main.h"

#define OLED_PAGES (OLED_HEIGHT / 8u)
#define OLED_DATA_SIZE (OLED_WIDTH * OLED_PAGES)
#define OLED_CONTROL_COMMAND 0x00u
#define OLED_CONTROL_DATA    0x40u

/* Each byte of SSD1306 display memory represents a vertical column of 8 pixels.
   The first buffer byte is the I2C control byte; the remaining 1024 hold the image. */
static uint8_t frame[1u + OLED_DATA_SIZE];

/* Compact 5x7 font containing only the characters used on the level display.
   Each glyph has 5 vertical columns, with the least significant bit at the top. */
static const struct
{
    char character;
    uint8_t columns[5];
} font[] = {
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00}},
    {'0', {0x3E, 0x51, 0x49, 0x45, 0x3E}},
    {'1', {0x00, 0x42, 0x7F, 0x40, 0x00}},
    {'2', {0x42, 0x61, 0x51, 0x49, 0x46}},
    {'3', {0x21, 0x41, 0x45, 0x4B, 0x31}},
    {'4', {0x18, 0x14, 0x12, 0x7F, 0x10}},
    {'5', {0x27, 0x45, 0x45, 0x45, 0x39}},
    {'6', {0x3C, 0x4A, 0x49, 0x49, 0x30}},
    {'7', {0x01, 0x71, 0x09, 0x05, 0x03}},
    {'8', {0x36, 0x49, 0x49, 0x49, 0x36}},
    {'9', {0x06, 0x49, 0x49, 0x29, 0x1E}},
    {'+', {0x08, 0x08, 0x3E, 0x08, 0x08}},
    {'-', {0x08, 0x08, 0x08, 0x08, 0x08}},
    {'.', {0x00, 0x60, 0x60, 0x00, 0x00}},
    {'A', {0x7E, 0x11, 0x11, 0x11, 0x7E}},
    {'D', {0x7F, 0x41, 0x41, 0x22, 0x1C}},
    {'E', {0x7F, 0x49, 0x49, 0x49, 0x41}},
    {'G', {0x3E, 0x41, 0x49, 0x49, 0x7A}},
    {'I', {0x00, 0x41, 0x7F, 0x41, 0x00}},
    {'L', {0x7F, 0x40, 0x40, 0x40, 0x40}},
    {'M', {0x7F, 0x02, 0x0C, 0x02, 0x7F}},
    {'O', {0x3E, 0x41, 0x41, 0x41, 0x3E}},
    {'P', {0x7F, 0x09, 0x09, 0x09, 0x06}},
    {'R', {0x7F, 0x09, 0x19, 0x29, 0x46}},
    {'T', {0x01, 0x01, 0x7F, 0x01, 0x01}},
    {'U', {0x3F, 0x40, 0x40, 0x40, 0x3F}},
    {'V', {0x1F, 0x20, 0x40, 0x20, 0x1F}},
    {'X', {0x63, 0x14, 0x08, 0x14, 0x63}},
    {'Y', {0x07, 0x08, 0x70, 0x08, 0x07}}
};

bool oled_init(void)
{
    /* SSD1306 controller commands for a 128x64 display with an internal charge pump. */
    const uint8_t commands[] = {
        OLED_CONTROL_COMMAND,
        0xAE,            /* Turn off the display during configuration. */
        0xD5, 0x80,      /* Refresh rate. */
        0xA8, 0x3F,      /* 64 rows. */
        0xD3, 0x00,      /* Display offset = 0. */
        0x40,            /* Display start line = 0. */
        0x8D, 0x14,      /* Enable the internal charge pump. */
        0x20, 0x00,      /* Horizontal memory addressing. */
        0xA1, 0xC8,      /* Display orientation. */
        0xDA, 0x12,      /* COM configuration for 128x64. */
        0x81, 0x7F,      /* Contrast. */
        0xD9, 0xF1,      /* Pre-charge period. */
        0xDB, 0x40,      /* VCOMH level. */
        0xA4, 0xA6,      /* Display RAM contents, normal colors. */
        0x2E             /* Disable scrolling. */
    };
    if (!i2c1_write(OLED_ADDRESS, commands, sizeof(commands)))
    {
        return false;
    }
    oled_clear();
    if (!oled_update())
    {
        return false;
    }
    const uint8_t display_on[] = {OLED_CONTROL_COMMAND, 0xAF};
    return i2c1_write(OLED_ADDRESS, display_on, sizeof(display_on));
}

void oled_clear(void)
{
    frame[0] = OLED_CONTROL_DATA;
    for (size_t i = 1u; i < sizeof(frame); ++i)
    {
        frame[i] = 0u;
    }
}

static void draw_pixel(uint16_t x, uint16_t y)
{
    if (x < OLED_WIDTH && y < OLED_HEIGHT)
    {
        const size_t index = 1u + (y / 8u) * OLED_WIDTH + x;
        frame[index] |= (uint8_t)(1u << (y % 8u));
    }
}

static const uint8_t *find_glyph(char character)
{
    for (size_t i = 0u; i < sizeof(font) / sizeof(font[0]); ++i)
    {
        if (font[i].character == character)
        {
            return font[i].columns;
        }
    }
    return font[0].columns;
}

void oled_draw_text(uint16_t x, uint16_t y, const char *text, uint8_t scale)
{
    while (*text != '\0' && x < OLED_WIDTH)
    {
        const uint8_t *glyph = find_glyph(*text++);
        for (uint8_t column = 0u; column < 5u; ++column)
        {
            for (uint8_t row = 0u; row < 7u; ++row)
            {
                if ((glyph[column] & (1u << row)) != 0u)
                {
                    /* Scale each pixel to a scale x scale square. */
                    for (uint8_t dy = 0u; dy < scale; ++dy)
                    {
                        for (uint8_t dx = 0u; dx < scale; ++dx)
                        {
                            draw_pixel(x + column * scale + dx, y + row * scale + dy);
                        }
                    }
                }
            }
        }
        x += 6u * scale;
    }
}

bool oled_update(void)
{
    /* Set the write area, then transmit the entire buffer. */
    const uint8_t window[] = {
        OLED_CONTROL_COMMAND, 0x21, 0u, OLED_WIDTH - 1u, 0x22, 0u, OLED_PAGES - 1u
    };
    return i2c1_write(OLED_ADDRESS, window, sizeof(window)) &&
           i2c1_write(OLED_ADDRESS, frame, sizeof(frame));
}
