#include "app.h"
#include "tim.h"

#define BLDC_DUTY_MAX_PERMILLE 1000U
#define BLDC_PWM_PERIOD_TICKS  (3600U)
#define BLDC_LOW_GATE_ON       GPIO_PIN_RESET
#define BLDC_LOW_GATE_OFF      GPIO_PIN_SET
#define BLDC_START_STEP_MS     80U
#define BLDC_MIN_STEP_MS       8U
#define BLDC_RAMP_STEP_MS      2U
#define BLDC_RAMP_INTERVAL     12U

typedef enum
{
  BLDC_PHASE_A = 0,
  BLDC_PHASE_B,
  BLDC_PHASE_C,
  BLDC_PHASE_NONE
} BLDC_Phase_t;

typedef struct
{
  BLDC_Phase_t high_phase;
  BLDC_Phase_t low_phase;
} BLDC_Commutation_t;

static const BLDC_Commutation_t bldc_table[BLDC_STEP_COUNT] =
{
  {BLDC_PHASE_A, BLDC_PHASE_B},  /* A+B-: A+ upper PWM, B- lower GPIO on */
  {BLDC_PHASE_A, BLDC_PHASE_C},  /* A+C-: A+ upper PWM, C- lower GPIO on */
  {BLDC_PHASE_B, BLDC_PHASE_C},  /* B+C-: B+ upper PWM, C- lower GPIO on */
  {BLDC_PHASE_B, BLDC_PHASE_A},  /* B+A-: B+ upper PWM, A- lower GPIO on */
  {BLDC_PHASE_C, BLDC_PHASE_A},  /* C+A-: C+ upper PWM, A- lower GPIO on */
  {BLDC_PHASE_C, BLDC_PHASE_B},  /* C+B-: C+ upper PWM, B- lower GPIO on */
};

static uint16_t bldc_duty_permille = 0U;
static BLDC_Step_t bldc_step = BLDC_STEP_A_PLUS_B_MINUS;
static uint32_t bldc_last_step_tick = 0U;
static uint32_t bldc_step_interval_ms = BLDC_START_STEP_MS;
static uint16_t bldc_ramp_count = 0U;

static uint32_t BLDC_DutyToCompare(uint16_t duty_permille)
{
  if (duty_permille > BLDC_DUTY_MAX_PERMILLE)
  {
    duty_permille = BLDC_DUTY_MAX_PERMILLE;
  }

  return (BLDC_PWM_PERIOD_TICKS * duty_permille) / BLDC_DUTY_MAX_PERMILLE;
}

static void BLDC_AllHighOff(void)
{
  /* Upper gates PA8/PA9/PA10 are TIM1 PWM outputs with active-low driver logic.
     CCR=0 keeps PWM output high for the whole period, so the upper gate is off. */
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0U);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0U);
}

static void BLDC_AllLowOff(void)
{
  /* Lower gates PB13/PB14/PB15 stay as normal GPIO outputs.
     Driver logic is inverted: high = off, low = on. */
  HAL_GPIO_WritePin(GPIOB, A__Pin | B__Pin | C__Pin, BLDC_LOW_GATE_OFF);
}

static void BLDC_SetHighPhase(BLDC_Phase_t phase, uint32_t compare)
{
  /* Only the selected upper phase receives PWM.
     With TIM1 PWM1 + low polarity, the active part of PWM is low level. */
  switch (phase)
  {
    case BLDC_PHASE_A:
      __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, compare);
      break;

    case BLDC_PHASE_B:
      __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, compare);
      break;

    case BLDC_PHASE_C:
      __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, compare);
      break;

    default:
      break;
  }
}

static void BLDC_SetLowPhase(BLDC_Phase_t phase)
{
  /* Only the selected lower phase is kept on as a GPIO low level.
     The other two lower phases remain high/off from BLDC_AllLowOff(). */
  switch (phase)
  {
    case BLDC_PHASE_A:
      HAL_GPIO_WritePin(A__GPIO_Port, A__Pin, BLDC_LOW_GATE_ON);
      break;

    case BLDC_PHASE_B:
      HAL_GPIO_WritePin(B__GPIO_Port, B__Pin, BLDC_LOW_GATE_ON);
      break;

    case BLDC_PHASE_C:
      HAL_GPIO_WritePin(C__GPIO_Port, C__Pin, BLDC_LOW_GATE_ON);
      break;

    default:
      break;
  }
}

void BLDC_Init(uint16_t duty_permille)
{
  BLDC_AllHighOff();
  BLDC_AllLowOff();

  bldc_step_interval_ms = BLDC_START_STEP_MS;
  bldc_ramp_count = 0U;
  bldc_last_step_tick = HAL_GetTick();

  BLDC_SetDuty(duty_permille);

  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);

  BLDC_Commutate(BLDC_STEP_A_PLUS_B_MINUS);
}

void BLDC_Stop(void)
{
  BLDC_AllHighOff();
  BLDC_AllLowOff();
  bldc_step_interval_ms = BLDC_START_STEP_MS;
  bldc_ramp_count = 0U;
}

void BLDC_SetDuty(uint16_t duty_permille)
{
  if (duty_permille > BLDC_DUTY_MAX_PERMILLE)
  {
    duty_permille = BLDC_DUTY_MAX_PERMILLE;
  }

  bldc_duty_permille = duty_permille;
  BLDC_Commutate(bldc_step);
}

void BLDC_Commutate(BLDC_Step_t step)
{
  uint32_t compare;

  if (step >= BLDC_STEP_COUNT)
  {
    return;
  }

  bldc_step = step;
  compare = BLDC_DutyToCompare(bldc_duty_permille);

  /* Six-step commutation rule:
     1. Turn all three upper PWM phases off: PA8/PA9/PA10 output high.
     2. Turn all three lower GPIO phases off: PB13/PB14/PB15 output high.
     3. Keep the requested lower phase on: selected PB pin output low.
     4. Apply PWM only to the requested upper phase.

     Example A+B-:
     A+ = PA8 PWM, B- = PB14 low/on.
     B+, C+, A-, C- all stay high/off because the driver is inverted. */
  BLDC_AllHighOff();
  BLDC_AllLowOff();

  BLDC_SetLowPhase(bldc_table[step].low_phase);
  BLDC_SetHighPhase(bldc_table[step].high_phase, compare);
}

void BLDC_NextStep(void)
{
  BLDC_Commutate((BLDC_Step_t)((bldc_step + 1U) % BLDC_STEP_COUNT));
}

void BLDC_OpenLoopTask(void)
{
  uint32_t now = HAL_GetTick();

  /* Open-loop startup test:
     the motor cannot rotate if BLDC_Commutate() is called only once.
     This task keeps advancing the six-step table and slowly shortens the
     commutation interval from 80 ms to 8 ms. Tune these values after the
     phase sequence and gate levels are confirmed on hardware. */
  if ((now - bldc_last_step_tick) < bldc_step_interval_ms)
  {
    return;
  }

  bldc_last_step_tick = now;
  BLDC_NextStep();

  if (bldc_step_interval_ms > BLDC_MIN_STEP_MS)
  {
    bldc_ramp_count++;
    if (bldc_ramp_count >= BLDC_RAMP_INTERVAL)
    {
      bldc_ramp_count = 0U;
      bldc_step_interval_ms -= BLDC_RAMP_STEP_MS;
    }
  }
}

BLDC_Step_t BLDC_GetStep(void)
{
  return bldc_step;
}
