#include <stdint.h>
#include <stdbool.h>

#include "display.h"
#include "touchpad.h"
#include "gpio.h"
#include "systick.h"
#include "buzz.h"

#include "stm32l5xx.h"

#define MCU_CLOCK_HZ 80000000     // Change this to match your clock config

void Init_Buzz(void)
{
    // Enable clocks
    RCC->AHB2ENR  |= RCC_AHB2ENR_GPIOAEN;      // Enable GPIOA clock
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;      // Enable TIM2 clock

    // Configure PA0 as alternate function TIM2_CH1
    GPIOA->MODER &= ~GPIO_MODER_MODE0_Msk;
    GPIOA->MODER |=  GPIO_MODER_MODE0_1;      // Alternate function mode

    GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL0_Msk;
    GPIOA->AFR[0] |=  (1 << GPIO_AFRL_AFSEL0_Pos); // AF1 for TIM2_CH1

    // Configure TIM2 for PWM output
    TIM2->PSC  = 0;                             // No prescaler
    TIM2->ARR  = 1000;                          // Default auto-reload period

    TIM2->CCMR1 |= TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2;  // PWM mode 1
    TIM2->CCMR1 |= TIM_CCMR1_OC1PE;                        // Enable preload

    TIM2->CCER  |= TIM_CCER_CC1E;                // Enable channel 1 output

    TIM2->CCR1 = 500;                            // 50% duty cycle


    DisplayPrint(BUZZ, 0, "Buzzer");
    DisplayPrint(BUZZ, 1, "Press 1-9");
}



void PlayBuzzerFrequency(uint32_t frequency)
	{
		if (frequency == 0) {
			TIM2->CR1 &= ~TIM_CR1_CEN;               // Stop PWM (silence)
		}
		else {
			uint32_t period = MCU_CLOCK_HZ / (frequency * 2);

			TIM2->ARR  = period;
			TIM2->CCR1 = period / 2;                 // 50% duty cycle

			TIM2->CR1 |= TIM_CR1_CEN;                // Start PWM output
		}
	}

void Task_Buzz(void){
	Press_t p = TouchInput(BUZZ);

	    if (p == 1) {
	        PlayBuzzerFrequency(0); // Button 1: silence
	    }
	    else if (p >= 2 && p <= 9) {
	        uint32_t freq = (p) * 200; // 2->200 Hz, 3->400 Hz, ..., 9->1600 Hz
	        PlayBuzzerFrequency(freq);
	    }
	    else {
	        PlayBuzzerFrequency(0); // No sound for anything else or no button
	    }
}
