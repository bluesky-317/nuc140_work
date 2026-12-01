#include "NUC100Series.h"
#include "dev_seg7.h"

/* segment bit position on PE0~PE7 */
#define SEG_A   (1u << 3)
#define SEG_B   (1u << 4)
#define SEG_C   (1u << 0)
#define SEG_D   (1u << 5)
#define SEG_E   (1u << 6)
#define SEG_F   (1u << 2)
#define SEG_G   (1u << 7)
#define SEG_DP  (1u << 1)

/* lit segments of 0~9 (1 = on, inverted when written because the lines are low-active) */
static const uint8_t seg7_font[10] =
{
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,          /* 0 */
    SEG_B | SEG_C,                                          /* 1 */
    SEG_A | SEG_B | SEG_D | SEG_E | SEG_G,                  /* 2 */
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_G,                  /* 3 */
    SEG_B | SEG_C | SEG_F | SEG_G,                          /* 4 */
    SEG_A | SEG_C | SEG_D | SEG_F | SEG_G,                  /* 5 */
    SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,          /* 6 */
    SEG_A | SEG_B | SEG_C,                                  /* 7 */
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,  /* 8 */
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G           /* 9 */
};

/* write segment pattern (1 = on) to PE0~PE7 */
static void Seg7_WriteSegments(uint8_t on)
{
    uint8_t off = (uint8_t)~on;

    PE0 = (off >> 0) & 1;
    PE1 = (off >> 1) & 1;
    PE2 = (off >> 2) & 1;
    PE3 = (off >> 3) & 1;
    PE4 = (off >> 4) & 1;
    PE5 = (off >> 5) & 1;
    PE6 = (off >> 6) & 1;
    PE7 = (off >> 7) & 1;
}

void Seg7_Open(void)
{
    GPIO_SetMode(PC, BIT4 | BIT5 | BIT6 | BIT7, GPIO_PMD_OUTPUT);
    GPIO_SetMode(PE, BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT5 | BIT6 | BIT7, GPIO_PMD_QUASI);
    Seg7_Close();
}

void Seg7_Close(void)
{
    PC4 = 0; PC5 = 0; PC6 = 0; PC7 = 0;
    Seg7_WriteSegments(0);
}

void Seg7_Show(uint8_t digit, uint8_t number)
{
    if (digit >= SEG7_DIGIT_NUM)
        return;

    /* all digits off first, so the new pattern never shows on the old digit */
    PC4 = 0; PC5 = 0; PC6 = 0; PC7 = 0;

    Seg7_WriteSegments((number <= 9) ? seg7_font[number] : 0);

    switch (digit)
    {
        case 0: PC4 = 1; break;
        case 1: PC5 = 1; break;
        case 2: PC6 = 1; break;
        case 3: PC7 = 1; break;
    }
}

void Seg7_ShowAll(const uint8_t num[SEG7_DIGIT_NUM])
{
    uint8_t i;

    /* num[0] is the leftmost digit (digit 3) */
    for (i = 0; i < SEG7_DIGIT_NUM; i++)
    {
        Seg7_Show(SEG7_DIGIT_NUM - 1 - i, num[i]);
        CLK_SysTickDelay(SEG7_SCAN_US);
    }

    Seg7_Close();
}
