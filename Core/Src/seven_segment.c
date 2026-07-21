#include "seven_segment.h"

#include "main.h"

#include <math.h>
#include <stdint.h>

#define SEG_BLANK    0x00U
#define SEG_MINUS    0x40U
#define SEG_E        0x79U
#define SEG_DP       0x80U
#define SEGMENT_MASK 0x00FFU
#define DIGIT_MASK   (DIG1_Pin | DIG2_Pin | DIG3_Pin | DIG4_Pin)

_Static_assert(SEG_A_Pin == GPIO_PIN_0, "segment table requires PB0 = a");
_Static_assert(SEG_B_Pin == GPIO_PIN_1, "segment table requires PB1 = b");
_Static_assert(SEG_C_Pin == GPIO_PIN_2, "segment table requires PB2 = c");
_Static_assert(SEG_D_Pin == GPIO_PIN_3, "segment table requires PB3 = d");
_Static_assert(SEG_E_Pin == GPIO_PIN_4, "segment table requires PB4 = e");
_Static_assert(SEG_F_Pin == GPIO_PIN_5, "segment table requires PB5 = f");
_Static_assert(SEG_G_Pin == GPIO_PIN_6, "segment table requires PB6 = g");
_Static_assert(SEG_DP_Pin == GPIO_PIN_7, "segment table requires PB7 = dp");

static volatile uint8_t display_buffer[4];
static uint8_t scan_digit;

static const uint16_t digit_pins[4] = {
  DIG1_Pin, DIG2_Pin, DIG3_Pin, DIG4_Pin
};

static const uint8_t segment_digits[10] = {
  0x3FU, /* 0 */
  0x06U, /* 1 */
  0x5BU, /* 2 */
  0x4FU, /* 3 */
  0x66U, /* 4 */
  0x6DU, /* 5 */
  0x7DU, /* 6 */
  0x07U, /* 7 */
  0x7FU, /* 8 */
  0x6FU  /* 9 */
};

static void Display_Commit(const uint8_t next[4])
{
  uint32_t interrupt_state = __get_PRIMASK();

  __disable_irq();
  for (uint32_t i = 0U; i < 4U; ++i)
  {
    display_buffer[i] = next[i];
  }
  if (interrupt_state == 0U)
  {
    __enable_irq();
  }
}

void SevenSegment_Init(void)
{
  const uint8_t startup[4] = {
    SEG_MINUS, SEG_MINUS, SEG_MINUS, SEG_MINUS
  };

  scan_digit = 0U;
  GPIOA->BSRR = ((uint32_t)DIGIT_MASK << 16U);
  GPIOB->BSRR = ((uint32_t)SEGMENT_MASK << 16U);
  Display_Commit(startup);
}

void SevenSegment_ShowTestNumber(void)
{
  const uint8_t test_number[4] = {
    segment_digits[1], segment_digits[2],
    segment_digits[3], segment_digits[4]
  };
  Display_Commit(test_number);
}

void SevenSegment_ShowTemperature(float temperature_c)
{
  uint8_t next[4] = {SEG_BLANK, SEG_BLANK, SEG_BLANK, SEG_BLANK};
  int32_t tenths;
  uint32_t magnitude;

  if (!isfinite(temperature_c) ||
      (temperature_c < -99.9f) || (temperature_c > 999.9f))
  {
    SevenSegment_ShowFault();
    return;
  }

  if (temperature_c >= 0.0f)
  {
    tenths = (int32_t)((temperature_c * 10.0f) + 0.5f);
  }
  else
  {
    tenths = (int32_t)((temperature_c * 10.0f) - 0.5f);
  }

  magnitude = (tenths < 0) ? (uint32_t)(-tenths) : (uint32_t)tenths;
  next[3] = segment_digits[magnitude % 10U];
  next[2] = segment_digits[(magnitude / 10U) % 10U] | SEG_DP;

  if (tenths < 0)
  {
    if (magnitude >= 100U)
    {
      next[0] = SEG_MINUS;
      next[1] = segment_digits[(magnitude / 100U) % 10U];
    }
    else
    {
      next[1] = SEG_MINUS;
    }
  }
  else
  {
    if (magnitude >= 100U)
    {
      next[1] = segment_digits[(magnitude / 100U) % 10U];
    }
    if (magnitude >= 1000U)
    {
      next[0] = segment_digits[(magnitude / 1000U) % 10U];
    }
  }

  Display_Commit(next);
}

void SevenSegment_ShowFault(void)
{
  const uint8_t fault[4] = {SEG_E, SEG_E, SEG_E, SEG_E};
  Display_Commit(fault);
}

void SevenSegment_ScanTick(void)
{
  uint32_t segments = (uint32_t)display_buffer[scan_digit] & SEGMENT_MASK;
  uint32_t segment_reset = ((uint32_t)SEGMENT_MASK & ~segments) << 16U;

  /* The 9013 NPN digit drivers are active high. */
  GPIOA->BSRR = ((uint32_t)DIGIT_MASK << 16U);
  GPIOB->BSRR = segment_reset | segments;

  if (segments != SEG_BLANK)
  {
    GPIOA->BSRR = digit_pins[scan_digit];
  }

  scan_digit = (uint8_t)((scan_digit + 1U) & 0x03U);
}
