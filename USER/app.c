#include "app.h"
#include "tim.h"

#define BLDC_DUTY_MAX_PERMILLE 1000U
#define BLDC_PWM_PERIOD_TICKS  (3600U)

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
  {BLDC_PHASE_A, BLDC_PHASE_B},
  {BLDC_PHASE_A, BLDC_PHASE_C},
  {BLDC_PHASE_B, BLDC_PHASE_C},
  {BLDC_PHASE_B, BLDC_PHASE_A},
  {BLDC_PHASE_C, BLDC_PHASE_A},
  {BLDC_PHASE_C, BLDC_PHASE_B},
};

static uint16_t bldc_duty_permille = 0U;
static BLDC_Step_t bldc_step = BLDC_STEP_A_PLUS_B_MINUS;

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
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0U);
  __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0U);
}

static void BLDC_AllLowOff(void)
{
  HAL_GPIO_WritePin(GPIOB, A__Pin | B__Pin | C__Pin, GPIO_PIN_SET);
}

static void BLDC_SetHighPhase(BLDC_Phase_t phase, uint32_t compare)
{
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
  switch (phase)
  {
    case BLDC_PHASE_A:
      HAL_GPIO_WritePin(A__GPIO_Port, A__Pin, GPIO_PIN_RESET);
      break;

    case BLDC_PHASE_B:
      HAL_GPIO_WritePin(B__GPIO_Port, B__Pin, GPIO_PIN_RESET);
      break;

    case BLDC_PHASE_C:
      HAL_GPIO_WritePin(C__GPIO_Port, C__Pin, GPIO_PIN_RESET);
      break;

    default:
      break;
  }
}

void BLDC_Init(uint16_t duty_permille)
{
  BLDC_AllHighOff();
  BLDC_AllLowOff();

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

  BLDC_AllHighOff();
  BLDC_AllLowOff();

  BLDC_SetLowPhase(bldc_table[step].low_phase);
  BLDC_SetHighPhase(bldc_table[step].high_phase, compare);
}

void BLDC_NextStep(void)
{
  BLDC_Commutate((BLDC_Step_t)((bldc_step + 1U) % BLDC_STEP_COUNT));
}

BLDC_Step_t BLDC_GetStep(void)
{
  return bldc_step;
}
