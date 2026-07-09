#ifndef __APP_H_
#define __APP_H_

#include "main.h"

typedef enum
{
  BLDC_STEP_A_PLUS_B_MINUS = 0,  /* A+B- */
  BLDC_STEP_A_PLUS_C_MINUS,      /* A+C- */
  BLDC_STEP_B_PLUS_C_MINUS,      /* B+C- */
  BLDC_STEP_B_PLUS_A_MINUS,      /* B+A- */
  BLDC_STEP_C_PLUS_A_MINUS,      /* C+A- */
  BLDC_STEP_C_PLUS_B_MINUS,      /* C+B- */
  BLDC_STEP_COUNT
} BLDC_Step_t;

void BLDC_Init(uint16_t duty_permille);
void BLDC_Stop(void);
void BLDC_SetDuty(uint16_t duty_permille);
void BLDC_Commutate(BLDC_Step_t step);
void BLDC_NextStep(void);
void BLDC_TIM4_1ms_IRQHandler(void);
BLDC_Step_t BLDC_GetStep(void);

#endif
