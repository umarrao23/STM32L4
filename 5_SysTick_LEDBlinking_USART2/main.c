//-------------------------------------------------------------------------------------------
// Title        : SysTick Delay, LED Blinking and USART2 Transmission
// Author       : Umar Wahid
// Board        : STM32L476RG Nucleo
// IDE          : STM32CubeIDE 1.18.1
// Created      : 24th November 2026
// Files        : main.c, systick.c, systick.h, uart.c, uart.h
//
// Operation
//   - Initialize USART2 and configure the onboard green LED.
//   - Generate a one-second delay using the SysTick timer.
//   - Transmit "A second just passed!" through USART2.
//   - Toggle the onboard LED approximately every second.
//   - Display the transmitted message on RealTerm.
//
// Pin Configuration
//   PA2  - USART2_TX
//   PA5  - Green user LED (LD2)
//
// Configuration
//   System clock       : 4 MHz
//   Programming method : Register-level programming
//   Timer              : SysTick
//   Delay              : 1000 ms
//   Timer method       : Polling
//   USART2             : 115200 baud, 8 data bits, no parity, 1 stop bit
//   Serial terminal    : RealTerm
//-------------------------------------------------------------------------------------------


//1) Open data sheet to see UART modules on page 17 block diagram
//2) APB1 is connected to USART 2. enable clock to it
//   In reference manual search abp1enr . bit 17 is for USART2 . 1 to enable it
//3) to see the pins of USART 2 . search alterante function on data sheet
//   (PA2 TX and PA3 RX) and alternate function type is AF7


#include <stdint.h>
#include <stdio.h>
#include "stm32l4xx.h"
#include "uart.h"
#include "systick.h"

#define PIN_5               (1U << 5)
#define LED_PIN             PIN_5
#define GPIOAEN             (1U << 0) // enable GPIOA clock


int main(void)
{
    // 1) Enable clock access to GPIOA
    RCC->AHB2ENR |= GPIOAEN;

    // 2) Set PA5 as output pin (MODER5 = 01)
    GPIOA->MODER |=  (1U << 10); // set bit 10
    GPIOA->MODER &= ~(1U << 11); // clear bit 11

	uart2_tx_init();


    while (1)
    {
    	systickDelayMs(1000);
    	printf("A second just passed!\n\r");
    	GPIOA->ODR^=LED_PIN;
    }
}




