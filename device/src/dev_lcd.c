#include <string.h>
#include "NUC100Series.h"
#include "dev_lcd.h"
#include "dev_font8x16.h"

/* ---- controller commands (UC1601 command set) ---- */
#define LCD_CMD_SYSTEM_RESET    0xE2
#define LCD_CMD_BIAS_1_9        0xEB            /* LCD bias ratio = 1/9           */
#define LCD_CMD_CONTRAST        0x81            /* followed by 1 byte: 0x00~0xFF  */
#define LCD_CMD_MAPPING         0xC0            /* MX = 0, MY = 0                 */
#define LCD_CMD_DISPLAY_OFF     0xAE
#define LCD_CMD_DISPLAY_ON      0xAF
#define LCD_CMD_PAGE(p)         (0xB0 | ((p) & 0x0F))
#define LCD_CMD_COL_MSB(c)      (0x10 | (((c) >> 4) & 0x0F))
#define LCD_CMD_COL_LSB(c)      (0x00 | ((c) & 0x0F))

#define LCD_DATA_FLAG           0x100           /* bit8 = 1 : display data        */

#define LCD_RAM_COLUMNS         132             /* controller RAM columns 0~131   */
#define LCD_PAGES               (LCD_HEIGHT / 8)

/*
 * With mapping MX = 0 the panel is mirrored: screen x (0 = left) is RAM column 129 - x.
 * The column address auto-increments after each data byte, so text is sent from the
 * rightmost pixel of the string to the leftmost one.
 */
#define LCD_COL_OF_X(x)         (129 - (x))

/* send one 9-bit word to the LCD */
static void LCD_Send(uint16_t word)
{
    SPI_SET_SS0_LOW(SPI3);
    SPI_WRITE_TX0(SPI3, word);
    SPI_TRIGGER(SPI3);
    while (SPI_IS_BUSY(SPI3));
    SPI_SET_SS0_HIGH(SPI3);
}

static void LCD_Cmd(uint8_t cmd)
{
    LCD_Send(cmd);
}

static void LCD_Data(uint8_t data)
{
    LCD_Send(LCD_DATA_FLAG | data);
}

static void LCD_GotoPageCol(uint8_t page, uint8_t col)
{
    LCD_Cmd(LCD_CMD_PAGE(page));
    LCD_Cmd(LCD_CMD_COL_MSB(col));
    LCD_Cmd(LCD_CMD_COL_LSB(col));
}

/* fill one RAM page (all 132 columns) with zero */
static void LCD_ClearPage(uint8_t page)
{
    uint8_t col;

    LCD_GotoPageCol(page, 0);
    for (col = 0; col < LCD_RAM_COLUMNS; col++)
        LCD_Data(0x00);
}

void LCD_Init(void)
{
    /* SPI3 master, 9-bit words, 1 MHz, chip select driven by software */
    SPI_Open(SPI3, SPI_MASTER, SPI_MODE_0, 9, 1000000);
    SPI_DisableAutoSS(SPI3);
    SPI_SET_SS0_HIGH(SPI3);

    CLK_SysTickDelay(10000);                    /* LCD power settle            */
    LCD_Cmd(LCD_CMD_SYSTEM_RESET);
    CLK_SysTickDelay(10000);                    /* wait reset done             */

    LCD_Cmd(LCD_CMD_BIAS_1_9);
    LCD_Cmd(LCD_CMD_CONTRAST);
    LCD_Cmd(LCD_CONTRAST);
    LCD_Cmd(LCD_CMD_MAPPING);

    LCD_Clear();
    LCD_Open();
}

void LCD_Open(void)
{
    LCD_Cmd(LCD_CMD_DISPLAY_ON);
}

void LCD_Close(void)
{
    LCD_Cmd(LCD_CMD_DISPLAY_OFF);
}

void LCD_Clear(void)
{
    uint8_t page;

    for (page = 0; page < LCD_PAGES; page++)
        LCD_ClearPage(page);
}

void LCD_ClearLine(uint8_t line)
{
    if (line >= LCD_LINE_NUM)
        return;

    LCD_ClearPage(line * 2);
    LCD_ClearPage(line * 2 + 1);
}

void LCD_PrintLine(uint8_t line, const char *text)
{
    uint8_t  len, half;
    int8_t   k, i;
    uint8_t  ch;
    const uint8_t *glyph;

    if (line >= LCD_LINE_NUM || text == 0)
        return;

    len = (uint8_t)strlen(text);
    if (len > LCD_LINE_CHARS)
        len = LCD_LINE_CHARS;
    if (len == 0)
        return;

    for (half = 0; half < 2; half++)            /* upper page, then lower page */
    {
        LCD_GotoPageCol(line * 2 + half, LCD_COL_OF_X(len * 8 - 1));

        for (k = len - 1; k >= 0; k--)          /* last char first */
        {
            ch = (uint8_t)text[k];
            if (ch < FONT8X16_FIRST || ch > FONT8X16_LAST)
                ch = ' ';
            glyph = &font8x16[(ch - FONT8X16_FIRST) * 16 + half * 8];

            for (i = 7; i >= 0; i--)            /* right column first */
                LCD_Data(glyph[i]);
        }
    }
}
