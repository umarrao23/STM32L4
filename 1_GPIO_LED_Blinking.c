//-------------------------------------------------------------------------------------------
// Title        : GPIO LED Blinking Using Register-Level Programming
// Author       : Umar Wahid
// Board        : STM32L476RG Nucleo
// IDE          : STM32CubeIDE 1.18.1
// Created      : 2nd Oct 2026
// File         : main.c
//
// Operation
//   - Enable clock access to GPIOA using the RCC AHB2ENR register.
//   - Configure PA5 as a digital output using the MODER register.
//   - Control the onboard green LED using the Output Data Register (ODR).
//   - Toggle the LED state using the bitwise XOR operator.
//   - Generate a software delay using a for loop of 100,000 iterations.
//   - Continuously turn the LED ON and OFF inside an infinite loop.
//
// Pin Configuration
//   PA5  - Green user LED (LD2), active high
//
// Configuration
//   System clock         : 4 MHz internal clock
//   Programming method   : Register-level programming
//   Programming language : Embedded C

//-------------------------------------------------------------------------------------------




#include "stm32l4xx.h"

#define 	PIN_5		(1U<<5)
#define 	LED_PIN		PIN_5
#define 	GPIOAEN		(1U<<0)



int main(void)
{
	RCC->AHB2ENR |=GPIOAEN;
	GPIOA->MODER |=(1U<<10);
	GPIOA->MODER &=(1U<<11);

	while(1)
	{
		GPIOA->ODR ^=LED_PIN;
		for (int i=0;i<100000;i++)
		{}
	}

}
