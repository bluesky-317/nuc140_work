//
// my_seg7.c : self-written 4-digit 7-segment driver (does NOT use the BSP Seven_Segment.c)
//
// Hardware (Nu-LB-NUC140):
//   PE0~PE7 : segment lines, active LOW (0 = segment lit)  -> low 8 bits of PE->DOUT
//   PC4~PC7 : digit enable, active HIGH; PC4 = rightmost digit, PC7 = leftmost
//   Only one digit can be lit at a time, so the digits must be scanned
//   (multiplexed) continuously by calling MySeg7_Refresh() in the main loop.
//
#include "NUC100Series.h"
#include "my_seg7.h"

// Which PE bit drives which segment
#define SEG_C    (1u << 0)
#define SEG_DP   (1u << 1)
#define SEG_F    (1u << 2)
#define SEG_A    (1u << 3)
#define SEG_B    (1u << 4)
#define SEG_D    (1u << 5)
#define SEG_E    (1u << 6)
#define SEG_G    (1u << 7)

#define SEG_MASK          0xFFu   // PE0~PE7
#define DIGIT_MASK        0xF0u   // PC4~PC7
#define DIGIT_SHIFT       4       // PC4 is digit 0
#define MYSEG7_ON_TIME_US 1000    // each digit is lit 1 ms per scan

// Segments that are ON for each number
static const uint8_t MySeg7_Font[10] = {
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F,          // 0
    SEG_B | SEG_C,                                          // 1
    SEG_A | SEG_B | SEG_D | SEG_E | SEG_G,                  // 2
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_G,                  // 3
    SEG_B | SEG_C | SEG_F | SEG_G,                          // 4
    SEG_A | SEG_C | SEG_D | SEG_F | SEG_G,                  // 5
    SEG_A | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,          // 6
    SEG_A | SEG_B | SEG_C,                                  // 7
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_E | SEG_F | SEG_G,  // 8
    SEG_A | SEG_B | SEG_C | SEG_D | SEG_F | SEG_G           // 9
};

void MySeg7_Init(void)
{
    GPIO_SetMode(PC, BIT4 | BIT5 | BIT6 | BIT7, GPIO_PMD_OUTPUT);
    GPIO_SetMode(PE, BIT0 | BIT1 | BIT2 | BIT3 | BIT4 | BIT5 | BIT6 | BIT7, GPIO_PMD_QUASI);
    MySeg7_Off();
    PE->DOUT |= SEG_MASK;                         // all segments off
}

void MySeg7_Off(void)
{
    PC->DOUT &= ~DIGIT_MASK;                      // all digits off
}

void MySeg7_ShowDigit(uint8_t pos, uint8_t value)
{
    uint8_t lit = (value < 10) ? MySeg7_Font[value] : 0;
    if (pos >= MYSEG7_DIGITS) return;
    MySeg7_Off();                                 // avoid ghosting while changing segments
    PE->DOUT = (PE->DOUT & ~SEG_MASK) | (uint8_t)~lit;   // active low -> invert
    PC->DOUT |= 1u << (DIGIT_SHIFT + pos);
}

void MySeg7_Refresh(const uint8_t digits[MYSEG7_DIGITS])
{
    uint8_t i;
    for (i = 0; i < MYSEG7_DIGITS; i++) {
        // digits[0] is the leftmost digit = position 3
        MySeg7_ShowDigit((uint8_t)(MYSEG7_DIGITS - 1 - i), digits[i]);
        CLK_SysTickDelay(MYSEG7_ON_TIME_US);
    }
    MySeg7_Off();   // leave everything dark between scans (LCD updates, key scan ...)
}
