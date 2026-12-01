#include "NUC100Series.h"
#include "dev_keypad.h"

/* short wait so the read lines settle after a scan line changes */
static void Keypad_Settle(void)
{
    volatile uint32_t i;
    for (i = 0; i < 50; i++);
}

/* release all lines: every pin high (quasi mode weak pull-up) */
static void Keypad_Release(void)
{
    PA0 = 1; PA1 = 1; PA2 = 1;
    PA3 = 1; PA4 = 1; PA5 = 1;
}

/* one raw scan without debounce, returns 0~9 */
static uint8_t Keypad_ScanRaw(void)
{
    uint8_t col;
    uint8_t key = 0;

    for (col = 0; col < 3 && key == 0; col++)
    {
        Keypad_Release();

        /* col 0 -> PA2 (keys 1,4,7), col 1 -> PA1 (2,5,8), col 2 -> PA0 (3,6,9) */
        switch (col)
        {
            case 0: PA2 = 0; break;
            case 1: PA1 = 0; break;
            case 2: PA0 = 0; break;
        }
        Keypad_Settle();

        if      (PA3 == 0) key = col + 1;
        else if (PA4 == 0) key = col + 4;
        else if (PA5 == 0) key = col + 7;
    }

    Keypad_Release();
    return key;
}

void Keypad_Open(void)
{
    GPIO_SetMode(PA, BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT5, GPIO_PMD_QUASI);
    Keypad_Release();
}

uint8_t Keypad_Scan(void)
{
    uint8_t first, second;

    first = Keypad_ScanRaw();
    if (first == 0)
        return 0;

    /* wait for the contact bounce to end, then confirm the same key */
    CLK_SysTickDelay(KEYPAD_DEBOUNCE_US);
    second = Keypad_ScanRaw();

    return (first == second) ? first : 0;
}

/*
 * Non-blocking debounce: no delay inside, so a caller that keeps multiplexing
 * the 7-segment display is never stopped. Call it regularly (e.g. once per
 * display pass); a press or release is accepted only after the same raw value
 * is read KEYPAD_POLL_COUNT times in a row, otherwise the last accepted key stays.
 */
uint8_t Keypad_Poll(void)
{
    static uint8_t stable = 0;   /* accepted (debounced) key */
    static uint8_t last   = 0;   /* raw key of the previous call */
    static uint8_t count  = 0;   /* how many times in a row 'last' was read */
    uint8_t raw = Keypad_ScanRaw();

    if (raw != last)
    {
        last  = raw;
        count = 1;
    }
    else if (count < KEYPAD_POLL_COUNT)
    {
        count++;
    }

    if (count >= KEYPAD_POLL_COUNT)
        stable = last;

    return stable;
}
