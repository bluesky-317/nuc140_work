//
// my_lcd.c : self-written LCD driver (does NOT use the BSP LCD.c)
//
// Hardware (Nu-LB-NUC140):
//   LCD controller is connected to SPI3 (PD8=SS0, PD9=SCLK, PD11=MOSI).
//   Each transfer is 9 bits: bit8 = 0 -> command, bit8 = 1 -> display data.
//   Display RAM is 132 columns x 8 pages; one page = 8 pixel rows, LSB = top row.
//   The panel is mounted mirrored, so screen X maps to column (129 - X).
//
// Text is drawn with the self-made 5x7 font, stretched 2x vertically so one
// character occupies an 8x16 cell -> 4 lines x 16 characters.
//
#include <string.h>
#include "NUC100Series.h"
#include "my_lcd.h"
#include "my_font5x7.h"

#define MYLCD_RAM_COLUMNS   132          // controller RAM width
#define MYLCD_COL_OFFSET    129          // column = 129 - x  (mirrored panel)

// ---------------------------------------------------------------- low level

// Send one 9-bit word over SPI3 with manual chip select
static void MyLCD_Send9(uint16_t word9)
{
    SPI_SET_SS0_LOW(SPI3);
    SPI_WRITE_TX0(SPI3, word9);
    SPI_TRIGGER(SPI3);
    while (SPI_IS_BUSY(SPI3));
    SPI_SET_SS0_HIGH(SPI3);
}

static void MyLCD_WriteCommand(uint8_t cmd)
{
    MyLCD_Send9((uint16_t)cmd);              // bit8 = 0 : command
}

static void MyLCD_WriteData(uint8_t dat)
{
    MyLCD_Send9((uint16_t)(0x100 | dat));    // bit8 = 1 : data
}

// Set page (0..7) and RAM column (0..131)
static void MyLCD_SetAddress(uint8_t page, uint8_t column)
{
    MyLCD_WriteCommand((uint8_t)(0xB0 | (page & 0x0F)));            // page address
    MyLCD_WriteCommand((uint8_t)(0x10 | ((column >> 4) & 0x0F)));   // column MSB
    MyLCD_WriteCommand((uint8_t)(0x00 | (column & 0x0F)));          // column LSB
}

// Write one full page (128 bytes, index = screen X) to the panel.
// Screen X=127 is RAM column 2 and X=0 is column 129, and the column address
// auto-increments after every data write, so we write from X=127 down to X=0.
static void MyLCD_WritePage(uint8_t page, const uint8_t *buf)
{
    int16_t x;
    MyLCD_SetAddress(page, (uint8_t)(MYLCD_COL_OFFSET - (MYLCD_WIDTH - 1)));
    for (x = MYLCD_WIDTH - 1; x >= 0; x--)
        MyLCD_WriteData(buf[x]);
}

// Stretch a 7-bit font column to 14 bits (each pixel row doubled)
static uint16_t MyLCD_StretchColumn(uint8_t col)
{
    uint16_t out = 0;
    uint8_t  row;
    for (row = 0; row < 7; row++)
        if (col & (1u << row))
            out |= (uint16_t)(3u << (row * 2));
    return out;
}

// ---------------------------------------------------------------- public API

void MyLCD_Init(void)
{
    // SPI3 master, mode 0 (clock idle low), 9-bit words, 1 MHz, manual SS
    SPI_Open(SPI3, SPI_MASTER, SPI_MODE_0, 9, 1000000);
    SPI_DisableAutoSS(SPI3);

    MyLCD_WriteCommand(0xEB);   // set LCD bias ratio
    MyLCD_WriteCommand(0x81);   // set contrast (next byte = value)
    MyLCD_WriteCommand(0xA0);   //   contrast value
    MyLCD_WriteCommand(0xC0);   // set LCD mapping control
    MyLCD_WriteCommand(0xAF);   // display enable
}

void MyLCD_Clear(void)
{
    uint8_t  page;
    uint16_t col;
    for (page = 0; page < MYLCD_PAGES; page++) {
        MyLCD_SetAddress(page, 0);
        for (col = 0; col < MYLCD_RAM_COLUMNS; col++)
            MyLCD_WriteData(0x00);
    }
}

void MyLCD_ClearLine(uint8_t line)
{
    MyLCD_PrintLine(line, "");
}

void MyLCD_PrintLine(uint8_t line, const char *text)
{
    // buf[0] = page line*2   : pixel rows 0..7 of the line
    // buf[1] = page line*2+1 : pixel rows 8..15 of the line
    static uint8_t buf[2][MYLCD_WIDTH];
    uint8_t  i, k, x, c;
    uint16_t bits;
    const uint8_t *glyph;

    if (line >= MYLCD_LINES) return;
    memset(buf, 0, sizeof(buf));                       // chars not written stay blank

    for (i = 0; i < MYLCD_CHARS_PER_LINE && text[i] != '\0'; i++) {
        c = (uint8_t)text[i];
        if (c < MYFONT_FIRST || c > MYFONT_LAST) c = ' ';
        glyph = &MyFont5x7[(c - MYFONT_FIRST) * MYFONT_WIDTH];

        // 8-pixel cell: 1 blank column, 5 glyph columns, 2 blank columns
        for (k = 0; k < MYFONT_WIDTH; k++) {
            x = (uint8_t)(i * 8 + 1 + k);
            bits = (uint16_t)(MyLCD_StretchColumn(glyph[k]) << 1);  // 1-pixel top margin
            buf[0][x] = (uint8_t)(bits & 0xFF);
            buf[1][x] = (uint8_t)(bits >> 8);
        }
    }

    for (k = 0; k < 2; k++)
        MyLCD_WritePage((uint8_t)(line * 2 + k), buf[k]);
}
