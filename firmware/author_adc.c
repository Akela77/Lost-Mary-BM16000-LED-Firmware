/* Original APP_AdcConfig from the user-supplied PUYA_WS2812 project.
 * Only adaptation inside that function: return error instead of fatal halt.
 * Actual HAL_ADC functions are compiled from the upstream SDK, not emulated. */
#include "py32f002b_hal.h"
#include <stdint.h>
static ADC_HandleTypeDef AdcHandle;
#define DIAG ((volatile uint32_t *)0x20000400u)
/* R13 runs with SysTick enabled, interrupts masked, LED timing in RAM.
 * Poll COUNTFLAG for HAL's synchronous timeout functions. Not a wall clock. */
static uint32_t hal_poll_tick;
uint32_t HAL_GetTick(void) {
    if (SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) ++hal_poll_tick;
    return hal_poll_tick;
}
HAL_StatusTypeDef HAL_InitTick(uint32_t priority) {
    (void)priority;
    SysTick->LOAD = 24000u - 1u;
    SysTick->VAL = 0u;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    return HAL_OK;
}
void author_hal_init(void) {
    SystemInit();
    /* Preserve run/STOP clock gates after genuine HAL_Init. */
    uint32_t apb1=RCC->APBENR1, apb2=RCC->APBENR2;
    (void)HAL_Init();
    RCC->APBENR2=apb2; RCC->APBENR1=apb1;
}
void HAL_MspInit(void) {
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
}
void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc) {
    (void)hadc;
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_ADC_CLK_ENABLE();
}
static int APP_AdcConfig(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};
  __HAL_RCC_ADC_FORCE_RESET();
  __HAL_RCC_ADC_RELEASE_RESET();                                                  /* Reset ADC */
  __HAL_RCC_ADC_CLK_ENABLE();                                                     /* Enable ADC clock */

  AdcHandle.Instance = ADC1;
  if (HAL_ADCEx_Calibration_Start(&AdcHandle) != HAL_OK)                         
  {
    return 0;
  }
  AdcHandle.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV2;                /* ADC clock no division */
  AdcHandle.Init.Resolution            = ADC_RESOLUTION_12B;                      /* 12bit */
  AdcHandle.Init.DataAlign             = ADC_DATAALIGN_RIGHT;                     /* Right alignment */
  AdcHandle.Init.ScanConvMode          = ADC_SCAN_DIRECTION_FORWARD;             /* Backward */
  AdcHandle.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;                     /* End flag */
  AdcHandle.Init.LowPowerAutoWait      = ENABLE;
  AdcHandle.Init.ContinuousConvMode    = DISABLE;
  AdcHandle.Init.DiscontinuousConvMode = DISABLE;
  AdcHandle.Init.ExternalTrigConv      = ADC_SOFTWARE_START;            /* External trigger: TIM1_TRGO */
  AdcHandle.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;  /* Triggered by both edges */
  
  //AdcHandle.Init.DMAContinuousRequests = DISABLE;                                 /* No DMA */
  AdcHandle.Init.Overrun               = ADC_OVR_DATA_OVERWRITTEN;
  AdcHandle.Init.SamplingTimeCommon    = ADC_SAMPLETIME_41CYCLES_5;
  if (HAL_ADC_Init(&AdcHandle) != HAL_OK)
  {
    return 0;
  }

  sConfig.Rank         = ADC_RANK_CHANNEL_NUMBER;
  sConfig.Channel      = ADC_CHANNEL_VREFINT;
  




  if (HAL_ADC_ConfigChannel(&AdcHandle, &sConfig) != HAL_OK)                      
  {
    return 0;
  }
  /* Start ADC with Interrupt 
  if (HAL_ADC_Start_IT(&AdcHandle) != HAL_OK)                                     
  {
    return 0;
  }*/
  return 1;
}
unsigned author_adc_raw(void) {
    /* Restore clock gates after this measurement, as in our prior firmware. */
    uint32_t apb1=*(volatile uint32_t *)0x4002103cu;
    uint32_t apb2=*(volatile uint32_t *)0x40021040u;
    unsigned raw=0xffffffffu;
    AdcHandle=(ADC_HandleTypeDef){0};
    HAL_MspInit();
    DIAG[1]=1;
    if (!APP_AdcConfig()) goto cleanup;
    DIAG[1]=2;
    DIAG[12]=HAL_ADC_Start(&AdcHandle);
    if (DIAG[12]!=HAL_OK) goto cleanup;
    DIAG[1]=3;
    DIAG[13]=HAL_ADC_PollForConversion(&AdcHandle,100u);
    if (DIAG[13]!=HAL_OK) goto cleanup;
    raw=HAL_ADC_GetValue(&AdcHandle);
    DIAG[1]=4;
cleanup:
    DIAG[2]=raw;
    DIAG[4]=ADC1->CR;
    DIAG[5]=ADC1->ISR;
    DIAG[6]=ADC1->CHSELR;
    DIAG[11]=ADC1->CCSR;
    DIAG[16]=ADC->CCR;
    DIAG[17]=ADC1->CFGR1;
    DIAG[18]=ADC1->CFGR2;
    DIAG[19]=ADC1->SMPR;
    DIAG[14]=AdcHandle.State;
    DIAG[15]=AdcHandle.ErrorCode;
    __HAL_RCC_ADC_FORCE_RESET();
    __HAL_RCC_ADC_RELEASE_RESET();
    *(volatile uint32_t *)0x40021040u=apb2;
    *(volatile uint32_t *)0x4002103cu=apb1;
    return raw;
}
