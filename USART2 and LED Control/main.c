//-------------------------------------------------------------------------------------------
// Title        : USART2 Serial Communication and LED Control
// Author       : Umar Wahid
// Board        : STM32L476RG Nucleo
// IDE          : STM32CubeIDE 1.18.1
// Created      : November 22, 2026
// Files        : main.c, uart.c, uart.h
//
// Operation
//   - Initialize USART2 for serial transmission and reception.
//   - Receive keyboard input from the computer through RealTerm.
//   - Turn ON the onboard LED when '1' is received.
//   - Turn OFF the onboard LED when any other character is received.
//
// Pin Configuration
//   PA2  - USART2_TX
//   PA3  - USART2_RX
//   PA5  - Green user LED (LD2)
//
// Configuration
//   System clock       : 4 MHz
//   Programming method : Register-level programming
//   USART2             : 115200 baud
//   Communication      : Polling
//   Serial terminal    : RealTerm
//-------------------------------------------------------------------------------------------











//1) Open data sheet to see UART modules on page 17 block diagram
//2) APB1 is connected to USART 2. enable clock to it
//   In reference manual search abp1enr . bit 17 is for USART2 . 1 to enable it
//3) to see the pins of USART 2 . search alterante function on data sheet
//   (PA2 TX and PA3 RX) and alternate function type is AF7

#include 	"stm32l4xx.h"
#include	<stdint.h>
#include 	<stdio.h>
#include	"uart.h"

#define GPIOAEN 	(1U<<0)
#define GPIOA_5		(1U<<5)
#define LED_PIN		GPIOA_5


char key;


int main(void)

{
	RCC->AHB2ENR |= GPIOAEN;
	uart2_rxtx_init();

	//2 SET PA5 AS OUTPUT PIN
	GPIOA->MODER |=(1U<<10);
	GPIOA->MODER &= ~(1U<<11);


	while(1)
	{
		key = uart2_read(USART2);
		if (key=='1')
		{
			GPIOA->ODR |=LED_PIN;
		}
		else
		{
			GPIOA->ODR &=~(LED_PIN);
		}
		//printf("hello from stm32l4.....\n\r");
	}

}




