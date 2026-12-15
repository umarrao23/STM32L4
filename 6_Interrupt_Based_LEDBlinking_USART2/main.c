//-------------------------------------------------------------------------------------------
// Title        : TIM1 Interrupt-Based LED Blinking and USART2 Transmission
// Author       : Umar Wahid
// Board        : STM32L476RG Nucleo
// IDE          : STM32CubeIDE 1.18.1
// Created      : November 28, 2026
// Files        : main.c, tim.c, tim.h, uart.c, uart.h
//
// Operation
//   - Initialize TIM1, USART2 and the onboard green LED.
//   - Configure TIM1 to generate an interrupt every second.
//   - Toggle the onboard LED whenever a TIM1 interrupt occurs.
//   - Transmit "A second passed from TIM1" through USART2.
//   - Display the transmitted message on RealTerm.
//
// Pin Configuration
//   PA2  - USART2_TX
//   PA5  - Green user LED (LD2)
//
// Configuration
//   System clock       : 4 MHz
//   Programming method : Register-level programming
//   Timer              : TIM1
//   Timer frequency    : 1 Hz
//   Timer mode         : Update interrupt
//   USART2             : 115200 baud
//   Serial terminal    : RealTerm
//-------------------------------------------------------------------------------------------


#include <stdint.h>
#include <stdio.h>
#include "stm32l4xx.h"
#include "uart.h"
#include "tim.h"

#define PIN_5               (1U << 5)
#define LED_PIN             PIN_5
#define GPIOAEN             (1U << 0) // enable GPIOA clock

static void tim1_callback(void);


int main(void)
{
    //Enable clock access to GPIOA
    RCC->AHB2ENR |= GPIOAEN;

    //Set PA5 as output pin (MODER5 = 01)
    GPIOA->MODER |=  (1U << 10); // set bit 10
    GPIOA->MODER &= ~(1U << 11); // clear bit 11



    uart2_tx_init();
    tim1_1hz_interrupt_init();

    while (1)
    {

    }
}

static void tim1_callback(void)
{
	printf("A second passed from TIM1 \n\r");
}


void TIM1_UP_TIM16_IRQHandler(void)// THIS FUNCTION NAME IS DEFINE IN STATUP THIS NAME IS DEFINED THERE
{
	//clear update flag
	TIM1->SR &=~SR_UIF;
	//Whenever the interrupt occurs we need to clear the flag as well

	//do something...
	tim1_callback();

	GPIOA->ODR ^= LED_PIN;

}

