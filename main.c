//
// Electronic Lock
//
// EVB : Nu-LB-NUC140
// MCU : NUC140VE3CN  (LQPF-100)
//
// Keypad : 1~6 = password digits, 7 = P (hold to peek), 9 = L (lock / unlock), 8 = unused
//
// LCD    : line 1 "Lock" / "Unlock"
//          line 2 "Password:" + one '*' per entered digit
//          line 4 "Bad password!" / "Access denied!"
// 7-seg  : unlocked : last 4 entered digits, empty places show 0 (0000 -> 0001 -> 0012 ...)
//          locked   : always 0000 (entered digits are not shown)
//          holding P : locked -> saved password, unlocked -> 0000
//
#include <string.h>
#include "NUC100Series.h"
#include "MCU_init.h"
#include "SYS_init.h"
#include "dev_keypad.h"
#include "dev_seg7.h"
#include "dev_lcd.h"

#define KEY_P          7
#define KEY_L          9
#define DIGIT_MIN      1
#define DIGIT_MAX      6

#define PWD_LEN        4             // password length
#define SEG_BLANK      0xFF          // Seg7 shows nothing for values > 9
#define PWD_TEXT       "Password:"
#define PWD_TEXT_LEN   9             // strlen(PWD_TEXT)

#define LCD_LINE_STATE 0             // LCD line 1
#define LCD_LINE_PWD   1             // LCD line 2
#define LCD_LINE_MSG   3             // LCD line 4

typedef enum { STATE_UNLOCK, STATE_LOCK } LockState;

static LockState state;
static uint8_t   password[PWD_LEN];  // password saved when locking
static uint8_t   input[PWD_LEN];     // last 4 entered digits, input[3] = newest
static uint8_t   inputLen;           // number of entered digits (may exceed 4 when locked)
static uint8_t   msgShown;           // 1 = a message is on LCD line 4

/*------------------------------ input buffer ------------------------------*/

static void Input_Clear(void)
{
	memset(input, SEG_BLANK, sizeof(input));
	inputLen = 0;
}

// shift in a new digit from the right
static void Input_Add(uint8_t digit)
{
	memmove(input, input + 1, PWD_LEN - 1);
	input[PWD_LEN - 1] = digit;
	if (inputLen < 255)
		inputLen++;
}

// correct only when exactly 4 digits were entered and they match
static uint8_t Input_IsCorrect(void)
{
	return (inputLen == PWD_LEN) && (memcmp(input, password, PWD_LEN) == 0);
}

/*------------------------------ display ------------------------------*/

static void Show_State(void)
{
	LCD_ClearLine(LCD_LINE_STATE);
	LCD_PrintLine(LCD_LINE_STATE, (state == STATE_LOCK) ? "Lock" : "Unlock");
}

// "Password :" followed by '*', padded with spaces to overwrite old stars
static void Show_Password(void)
{
	char    text[LCD_LINE_CHARS + 1];
	uint8_t i;

	memset(text, ' ', LCD_LINE_CHARS);
	text[LCD_LINE_CHARS] = '\0';
	memcpy(text, PWD_TEXT, PWD_TEXT_LEN);

	for (i = 0; i < inputLen && PWD_TEXT_LEN + i < LCD_LINE_CHARS; i++)
		text[PWD_TEXT_LEN + i] = '*';

	LCD_PrintLine(LCD_LINE_PWD, text);
}

// msg = 0 : clear the message line
static void Show_Message(const char *msg)
{
	LCD_ClearLine(LCD_LINE_MSG);
	if (msg)
		LCD_PrintLine(LCD_LINE_MSG, msg);
	msgShown = (msg != 0);
}

/*------------------------------ key handling ------------------------------*/

static void OnDigit(uint8_t digit)
{
	// unlocked: at most 4 digits ; locked: any length
	if (state == STATE_UNLOCK && inputLen >= PWD_LEN)
		return;

	Input_Add(digit);
	Show_Password();

	if (msgShown)                      // start of a new try, remove old message
		Show_Message(0);
}

static void OnLockKey(void)
{
	const char *msg = 0;

	if (state == STATE_UNLOCK)
	{
		if (inputLen == PWD_LEN)       // 4 digits of 1~6 -> lock
		{
			memcpy(password, input, PWD_LEN);
			state = STATE_LOCK;
		}
		else
			msg = "Bad password!";
	}
	else
	{
		if (Input_IsCorrect())         // correct -> back to initial state
			state = STATE_UNLOCK;
		else
			msg = "Access denied!";
	}

	Input_Clear();
	Show_State();
	Show_Password();
	Show_Message(msg);
}

/*------------------------------ 7-segment ------------------------------*/

static void Show_Seg7(uint8_t holdP)
{
	static const uint8_t zeros[PWD_LEN] = { 0, 0, 0, 0 };
	uint8_t num[PWD_LEN];
	uint8_t i;

	if (state == STATE_LOCK)
		Seg7_ShowAll(holdP ? password : zeros);   // entered digits stay hidden
	else if (holdP)
		Seg7_ShowAll(zeros);
	else
	{
		// unlocked : empty places show 0
		for (i = 0; i < PWD_LEN; i++)
			num[i] = (input[i] == SEG_BLANK) ? 0 : input[i];
		Seg7_ShowAll(num);
	}
}

/*------------------------------ main ------------------------------*/

int main(void)
{
	uint8_t key, lastKey = 0;

	SYS_Init();
	LCD_Init();
	Seg7_Open();
	Keypad_Open();

	// initial state : unlocked, no input
	state = STATE_UNLOCK;
	Input_Clear();
	Show_State();
	Show_Password();
	Show_Message(0);

	while(1)
	{
		key = Keypad_Poll();               // non-blocking, so the 7-seg never goes dark

		if (key != lastKey && key != 0)    // act once per key press
		{
			if (key >= DIGIT_MIN && key <= DIGIT_MAX)
				OnDigit(key);
			else if (key == KEY_L)
				OnLockKey();
		}
		lastKey = key;

		Show_Seg7(key == KEY_P);        // keep the 7-seg lit (multiplex)
	}
}
