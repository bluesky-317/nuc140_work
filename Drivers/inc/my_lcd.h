//
// my_lcd.h : self-written driver for the Nu-LB-NUC140 128x64 LCD (SPI3, 9-bit)
//            Replaces LCD.c / LCD.h from the BSP.
//
#ifndef __MY_LCD_H__
#define __MY_LCD_H__

#include <stdint.h>

#define MYLCD_WIDTH           128   // visible pixels in X
#define MYLCD_HEIGHT          64    // visible pixels in Y
#define MYLCD_PAGES           8     // 64 rows / 8 rows per page
#define MYLCD_LINES           4     // text lines (16 pixels tall each)
#define MYLCD_CHARS_PER_LINE  16    // 128 / 8 pixels per character cell

void MyLCD_Init(void);                                // open SPI3 and send the LCD init commands
void MyLCD_Clear(void);                               // clear the whole screen
void MyLCD_ClearLine(uint8_t line);                   // clear one text line (0..3)
void MyLCD_PrintLine(uint8_t line, const char *text); // print text on line 0..3, rest of the line is blanked

#endif
