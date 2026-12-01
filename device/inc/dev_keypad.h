#ifndef __DEV_KEYPAD_H__
#define __DEV_KEYPAD_H__

#include <stdint.h>

/*
 * 3x3 keypad on Nu-LB-NUC140
 *   PA0, PA1, PA2 : scan lines (driven low one at a time)
 *   PA3, PA4, PA5 : read lines (low = key pressed)
 *
 * Return value (same mapping as BSP ScanKey):
 *   PA2 low : PA3 -> 1, PA4 -> 4, PA5 -> 7
 *   PA1 low : PA3 -> 2, PA4 -> 5, PA5 -> 8
 *   PA0 low : PA3 -> 3, PA4 -> 6, PA5 -> 9
 *   0 = no key pressed
 */

#define KEYPAD_DEBOUNCE_US   20000   /* debounce time: 20 ms */
#define KEYPAD_POLL_COUNT    2       /* Keypad_Poll: equal reads in a row to accept a change */

void    Keypad_Open(void);   /* set PA0~PA5 to quasi-bidirectional mode */
uint8_t Keypad_Scan(void);   /* debounced scan (blocks KEYPAD_DEBOUNCE_US while a key is down), returns 0~9 */
uint8_t Keypad_Poll(void);   /* non-blocking debounced scan, call it regularly, returns 0~9 */

#endif /* __DEV_KEYPAD_H__ */
