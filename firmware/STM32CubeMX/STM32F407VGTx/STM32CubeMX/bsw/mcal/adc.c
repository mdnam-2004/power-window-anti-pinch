/**
 * @file adc.c
 * @brief MCAL: register-level ADC1 driver (PC0 / IN10).
 */
#include "adc.h"
#include "stm32f4xx.h"
#include <stddef.h>

#define ADC_CHANNEL      10U
#define ADC_TIMEOUT_LOOP 2000U

void Adc_Init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOCEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;
    (void)RCC->APB2ENR; /* Clock enable delay */

    GPIOC->MODER |= (3U << (0U * 2U));   /* PC0 analog */
    GPIOC->PUPDR &= ~(3U << (0U * 2U));

    ADC->CCR = (ADC->CCR & ~ADC_CCR_ADCPRE) | ADC_CCR_ADCPRE_0; /* PCLK2 / 4 = 21 MHz */

    ADC1->CR1 = 0U;                       /* 12-bit, no scan */
    ADC1->CR2 = 0U;                       /* Single conversion, right aligned */
    ADC1->SMPR1 = (ADC1->SMPR1 & ~ADC_SMPR1_SMP10) | (7U << ADC_SMPR1_SMP10_Pos); /* 480 cycles */
    ADC1->SQR1 = 0U;                      /* One conversion */
    ADC1->SQR3 = ADC_CHANNEL;
    ADC1->CR2 |= ADC_CR2_ADON;
}

int Adc_Read(uint16_t *value)
{
    if (value == NULL) {
        return -1;
    }

    ADC1->SR = 0U;
    ADC1->CR2 |= ADC_CR2_SWSTART;

    for (uint32_t i = 0U; i < ADC_TIMEOUT_LOOP; i++) {
        if (ADC1->SR & ADC_SR_EOC) {
            *value = (uint16_t)(ADC1->DR & 0x0FFFU);
            return 0;
        }
    }
    return -1;
}
