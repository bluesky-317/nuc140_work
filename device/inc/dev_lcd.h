#ifndef __DEV_LCD_H__
#define __DEV_LCD_H__

#include <stdint.h>

/*
 * 128x64 mono LCD on Nu-LB-NUC140 (UC1601-type controller)
 *   SPI3 : PD8 = SS0, PD9 = SCLK, PD11 = MOSI   (pins set by SYS_Init / MCU_init.h)
 *   each SPI word is 9 bits : bit8 = 0 command, bit8 = 1 display data
 *
 * Text mode : 8x16 font, 4 lines (0~3) x 16 characters
 */

#define LCD_WIDTH        128
#define LCD_HEIGHT       64
#define LCD_LINE_NUM     4                      /* text lines   */
#define LCD_LINE_CHARS   (LCD_WIDTH / 8)        /* chars / line */

#define LCD_CONTRAST     0xA0                   /* 0x00 ~ 0xFF  */

void LCD_Init(void);                            /* SPI3 + controller setup, clear, display on */
void LCD_Open(void);                            /* display on  (RAM content kept) */
void LCD_Close(void);                           /* display off (RAM content kept) */
void LCD_Clear(void);                           /* clear whole screen */
void LCD_PrintLine(uint8_t line, const char *text); /* print text at line 0~3, from column 0 */
void LCD_ClearLine(uint8_t line);               /* clear line 0~3 */

#endif /* __DEV_LCD_H__ */
