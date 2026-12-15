//-------------------------------------------------------------------------------------------
// Title        : GPIO Push Button and LED Control Using Register-Level Programming
// Author       : Umar Wahid
// Board        : STM32L476RG Nucleo
// IDE          : STM32CubeIDE 1.18.1
// Created      : September 27, 2026
// File         : main.c
//
// Operation
//   - Enable clock access to GPIOA and GPIOC using the RCC AHB2ENR register.
//   - Configure PA5 as a digital output using the MODER register.
//   - Configure PC13 as a digital input using the MODER register.
//   - Continuously monitor the user button using the polling technique.
//   - Read the button state using the Input Data Register.
//   - Turn ON the green LED when the user button is released.
//   - Turn OFF the green LED when the user button is pressed.
//   - Control the LED using the Bit Set/Reset Register.
//
// Pin Configuration
//   PA5  - Green user LED (LD2), active high
//   PC13 - Blue user button (B1), active low
//
// Configuration
//   System clock       : 4 MHz internal clock
//   Programming method : Register-level programming
//   Programming language: Embedded C
//   GPIOA Pin 5        : Digital output, push-pull
//   GPIOC Pin 13       : Digital input
//-------------------------------------------------------------------------------------------


#include "stm32l4xx.h"

#define 	PIN_5		(1U<<5)
#define 	LED_PIN		PIN_5
#define 	GPIOAEN		(1U<<0)
#define 	GPIOCEN		(1U<<2)
#define 	PIN_13		(1U<<13)
#define		BTN_PIN		PIN_13

int main(void)
{
	//1 enable clock access to gpioa
	RCC->AHB2ENR |=GPIOAEN;
	//enable clock access to gpioc
	RCC->AHB2ENR |=GPIOCEN;

	//2 set PA5 as output pin
	GPIOA->MODER |=(1U<<10);   //set bit 10 to 1
	GPIOA->MODER &=(1U<<11);	//set bit 11 to 0

	//set PA5 as input pin
	GPIOC->MODER &=~(1U<<26);
	GPIOC->MODER &=~(1U<<27);

	while(1)
	{
		//CHECK IF BUTTON IS PRESSED
		if (GPIOC->IDR & BTN_PIN)
		{

		GPIOA->BSRR |= (1U<<5);
		}
		else{
		GPIOA->BSRR |=(1U<<21);
		}
	}
}

//1 AHB2ENR -- enables clock -- to gpio a and c. On A led is connect on C button is connected
//2 moder -configure input output mode on GPIO-
//-configure PA5 as output pin (LED)
//-configure PC13 as input pin (Button)
//4 IDR- input data register - reads the input pin status of GPIO (PC13)
//5 BSRR - bit set/reset register - set PA5 high turns on led
