//
// main.c : 4-digit electronic lock (spec page 2)
//
// EVB : Nu-LB-NUC140
// MCU : NUC140VE3CN  (LQFP-100)
//
// Uses only the self-written drivers my_lcd / my_seg7 / my_keypad
// (no BSP LCD.c, Seven_Segment.c or Scankey.c).
//
// Keypad:   1 2 3
//           4 5 6
//           P . L      (P = key 7, L = key 9, key 8 unused)
//
// LCD line 0 : "Unlock" / "Lock"
// LCD line 1 : "Password:" + one '*' per digit typed
//              (unlocked: max 4 digits; locked: any length, at most 7 '*' fit on the line)
// LCD line 3 : "Bad password!" / "Access denied!"
// 7-segment  : unlocked -> digits typed so far (shifted in from the right, 0 padded)
//              locked   -> 0000, or the saved password while P is held
//              unlocked + P held -> 0000
//
#include <string.h>
#include "NUC100Series.h"
#include "MCU_init.h"
#include "SYS_init.h"
#include "my_lcd.h"
#include "my_seg7.h"
#include "my_keypad.h"

#define KEY_P            7
#define KEY_L            9
#define DIGIT_MIN        1
#define DIGIT_MAX        6
#define PW_LEN           4
#define MAX_STARS        7         // 16 chars - "Password:" (9 chars)

#define LINE_STATUS      0
#define LINE_PASSWORD    1
#define LINE_MESSAGE     3

static uint8_t isLocked = 0;
static uint8_t savedPw[PW_LEN];        // password set when locking
static uint8_t inputPw[PW_LEN];        // first 4 digits typed
static uint8_t inputCount = 0;         // digits typed (unlocked 0..4, locked 0..255)

// ------------------------------------------------------------ LCD helpers

static void ShowStatus(void)
{
    MyLCD_PrintLine(LINE_STATUS, isLocked ? "Lock" : "Unlock");
}

static void ShowPasswordLine(void)
{
    char line[] = "Password:*******";
    line[9 + (inputCount > MAX_STARS ? MAX_STARS : inputCount)] = '\0';  // one '*' per digit
    MyLCD_PrintLine(LINE_PASSWORD, line);
}

// ------------------------------------------------------------ key handling

static void OnDigitKey(uint8_t digit)
{
    if (!isLocked && inputCount >= PW_LEN) return;  // unlocked: 5th digit is ignored
    MyLCD_ClearLine(LINE_MESSAGE);
    if (inputCount < PW_LEN) inputPw[inputCount] = digit;  // only the first 4 are compared
    if (inputCount < 255)    inputCount++;                 // locked: any length (count saturates)
    ShowPasswordLine();
}

static void OnLockKey(void)
{
    uint8_t ok = isLocked ? (inputCount == PW_LEN && memcmp(inputPw, savedPw, PW_LEN) == 0)
                          : (inputCount == PW_LEN);

    MyLCD_ClearLine(LINE_MESSAGE);
    if (ok) {
        if (!isLocked) memcpy(savedPw, inputPw, PW_LEN);   // locking: remember password
        isLocked = !isLocked;                              // lock <-> unlock
        ShowStatus();
    } else {
        MyLCD_PrintLine(LINE_MESSAGE, isLocked ? "Access denied!" : "Bad password!");
    }
    inputCount = 0;                    // input is cleared either way
    ShowPasswordLine();
}

// What the 4 seven-segment digits should show right now (digits[0] = leftmost)
static void BuildSegDigits(uint8_t heldKey, uint8_t digits[MYSEG7_DIGITS])
{
    uint8_t i;
    memset(digits, 0, MYSEG7_DIGITS);

    if (heldKey == KEY_P) {
        if (isLocked) memcpy(digits, savedPw, PW_LEN);     // peek; unlocked shows 0000
    } else if (!isLocked) {
        for (i = 0; i < inputCount; i++)                   // right aligned: 1 -> 0001
            digits[MYSEG7_DIGITS - inputCount + i] = inputPw[i];
    }
}

// ------------------------------------------------------------ main

int main(void)
{
    uint8_t heldKey, pressedKey;
    uint8_t segDigits[MYSEG7_DIGITS];

    SYS_Init();             // clock + SPI3 pin setup (BSP, unchanged)

    MyLCD_Init();
    MyLCD_Clear();
    MySeg7_Init();
    MyKeypad_Init();

    ShowStatus();
    ShowPasswordLine();

    while (1) {
        heldKey = MyKeypad_Update(&pressedKey);

        if (pressedKey >= DIGIT_MIN && pressedKey <= DIGIT_MAX)
            OnDigitKey(pressedKey);
        else if (pressedKey == KEY_L)
            OnLockKey();
        // KEY_P only matters while held; key 8 is ignored

        BuildSegDigits(heldKey, segDigits);
        MySeg7_Refresh(segDigits);   // ~4 ms, also sets the debounce rate
    }
}
