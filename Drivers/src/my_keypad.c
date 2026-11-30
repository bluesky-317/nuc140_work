//
// my_keypad.c : self-written 3x3 keypad driver (does NOT use the BSP Scankey.c)
//
// Hardware (Nu-LB-NUC140), all pins quasi-bidirectional:
//   Columns (driven low one at a time): PA2 = left, PA1 = middle, PA0 = right
//   Rows    (read, pulled high)       : PA3 = top,  PA4 = middle, PA5 = bottom
//   A pressed key connects its column to its row, so the row reads 0.
//
#include "NUC100Series.h"
#include "my_keypad.h"

#define KEY_PINS         0x3Fu  // PA0~PA5
#define ROW_SHIFT        3      // rows start at PA3
#define DEBOUNCE_COUNT   3      // key must read the same this many calls in a row

void MyKeypad_Init(void)
{
    GPIO_SetMode(PA, BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT5, GPIO_PMD_QUASI);
    PA->DOUT |= KEY_PINS;                        // quasi mode: 1 = weak pull-up / input
}

uint8_t MyKeypad_ScanRaw(void)
{
    uint8_t col, row, rows;
    volatile uint8_t n;

    for (col = 0; col < 3; col++) {
        PA->DOUT = (PA->DOUT | KEY_PINS) & ~(1u << (2 - col));   // drive one column low
        for (n = 0; n < 20; n++);                                // let the line settle
        rows = (uint8_t)(PA->PIN >> ROW_SHIFT);
        for (row = 0; row < 3; row++) {
            if (!(rows & (1u << row))) {                         // row pulled low = pressed
                PA->DOUT |= KEY_PINS;
                return (uint8_t)(row * 3 + col + 1);
            }
        }
    }
    PA->DOUT |= KEY_PINS;
    return MYKEY_NONE;
}

uint8_t MyKeypad_Update(uint8_t *pressedEvent)
{
    static uint8_t lastRaw   = MYKEY_NONE;
    static uint8_t sameCount = 0;
    static uint8_t stableKey = MYKEY_NONE;
    uint8_t raw = MyKeypad_ScanRaw();

    *pressedEvent = MYKEY_NONE;

    if (raw != lastRaw) {                         // reading changed: start counting again
        lastRaw   = raw;
        sameCount = 0;
    } else if (sameCount < DEBOUNCE_COUNT) {
        sameCount++;
    }

    if (sameCount >= DEBOUNCE_COUNT && raw != stableKey) {
        stableKey     = raw;
        *pressedEvent = stableKey;                // new key (0 when released)
    }
    return stableKey;
}
