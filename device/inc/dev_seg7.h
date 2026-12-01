#ifndef __DEV_SEG7_H__
#define __DEV_SEG7_H__

#include <stdint.h>

/*
 * 4-digit 7-segment display on Nu-LB-NUC140
 *   PC4 ~ PC7 : digit select (output, 1 = digit on)
 *               digit 0 = PC4 (rightmost) ... digit 3 = PC7 (leftmost)
 *   PE0 ~ PE7 : segment lines (quasi mode, 0 = segment on)
 *               PE0=c PE1=dp PE2=f PE3=a PE4=b PE5=d PE6=e PE7=g
 */

#define SEG7_DIGIT_NUM   4
#define SEG7_SCAN_US     3000    /* on-time of each digit when multiplexing: 3 ms */

void Seg7_Open(void);                               /* init pins, all digits off */
void Seg7_Close(void);                              /* turn all digits off */
void Seg7_Show(uint8_t digit, uint8_t number);      /* digit 0~3, number 0~9 (others = blank) */
void Seg7_ShowAll(const uint8_t num[SEG7_DIGIT_NUM]); /* one multiplex pass, num[0] = leftmost */

#endif /* __DEV_SEG7_H__ */
