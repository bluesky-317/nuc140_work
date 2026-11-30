//
// my_seg7.h : self-written driver for the 4-digit 7-segment display
//             Replaces Seven_Segment.c / Seven_Segment.h from the BSP.
//
#ifndef __MY_SEG7_H__
#define __MY_SEG7_H__

#include <stdint.h>

#define MYSEG7_DIGITS  4
#define MYSEG7_BLANK   0xFF     // value meaning "this digit shows nothing"

void MySeg7_Init(void);                              // set PC4~7 / PE0~7 as outputs, all off
void MySeg7_Off(void);                               // turn every digit off
void MySeg7_ShowDigit(uint8_t pos, uint8_t value);   // pos 0 = rightmost .. 3 = leftmost, value 0~9
void MySeg7_Refresh(const uint8_t digits[MYSEG7_DIGITS]); // scan all 4 digits once, digits[0] = leftmost

#endif
