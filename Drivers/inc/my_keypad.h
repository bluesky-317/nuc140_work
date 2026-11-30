//
// my_keypad.h : self-written driver for the 3x3 keypad
//               Replaces Scankey.c / Scankey.h from the BSP.
//
//   Key numbers (as printed in the spec):
//      1 2 3
//      4 5 6
//      7 8 9      (7 = "P", 8 = unused, 9 = "L")
//
#ifndef __MY_KEYPAD_H__
#define __MY_KEYPAD_H__

#include <stdint.h>

#define MYKEY_NONE  0

void    MyKeypad_Init(void);                      // set PA0~PA5 to quasi-bidirectional mode
uint8_t MyKeypad_ScanRaw(void);                   // one immediate scan, returns 0 (none) or 1~9
uint8_t MyKeypad_Update(uint8_t *pressedEvent);   // debounced scan, call periodically:
                                                  //   return value  = key currently held (0 = none)
                                                  //   *pressedEvent = key that was just pressed, else 0

#endif
