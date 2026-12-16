//-------------------------------------------------------------------------------------------
// Title        : USART2 Character Transmission Using Register-Level Programming
// Author       : Umar Wahid
// Board        : STM32L476RG Nucleo
// IDE          : STM32CubeIDE 1.18.1
// Created      : 2nd oct 2026
// File         : main.c
//
// Operation
//   - Enable clock access to GPIOA using the RCC AHB2ENR register.
//   - Configure PA2 in alternate function mode using the MODER register.
//   - Select alternate function AF7 for USART2 transmission using the AFRL register.
//   - Enable clock access to USART2 using the RCC APB1ENR1 register.
//   - Calculate the baud rate divisor using the system clock frequency.
//   - Configure the baud rate using the Baud Rate Register (BRR).
//   - Enable the USART2 transmitter and peripheral using the CR1 register.
//   - Continuously monitor the TXE flag using the polling technique.
//   - Write the character 'Y' to the Transmit Data Register (TDR).
//   - Continuously transmit the character 'Y' to the computer without delay.
//   - Display the transmitted character on a serial terminal such as RealTerm.
//
// Pin Configuration
//   PA2  - USART2_TX (Alternate Function AF7)
//
// Configuration
//   System clock         : 4 MHz internal clock
//   APB1 clock           : 4 MHz
//   Programming method   : Register-level programming
//   Programming language : Embedded C
//   Peripheral           : USART2
//   Communication mode   : Asynchronous, transmit only (TX)
//   Baud rate            : 115200 bps (target)
//   Transmitted data     : Character 'Y' (ASCII 0x59)
//   Serial terminal      : RealTerm
//-------------------------------------------------------------------------------------------






//1) Open data sheet to see UART modules on page 17 block diagram
//2) APB1 is connected to USART 2. enable clock to it
//   In reference manual search abp1enr . bit 17 is for USART2 . 1 to enable it
//3) to see the pins of USART 2 . search alterante function on data sheet
//   (PA2 TX and PA3 RX) and alternate function type is AF7

#include 	"stm32l4xx.h"
#include	<stdint.h>

#define 	GPIOAEN		(1U<<0)
#define 	UART2EN		(1U<<17)

#define		SYS_FREQ	4000000 	//the defult frquency is 4mhz but weare using this. L4 defult frequency is 4 mhz and F4 is 60 mhz
									// system frequency is the frequency of our MC. What speed our MC is running. when we check the clock tree system frequency is taken and distributed to various parts of the MC
									//
#define 	APB1_CLK	SYS_FREQ
#define		CR1_TE		(1U<<3)

#define		CR1_TE		(1U<<3)
#define 	CR1_UE		(1U<<0)
#define 	ISR_TXE		(1U<<7)

static uint16_t compute_uart_div(uint32_t periphClk, uint32_t Baudrate);
static void uart_set_baudrate(USART_TypeDef*USARTx,uint32_t periphClk, uint32_t Baudrate);
static void uart2_write(USART_TypeDef*USARTx,uint8_t ch);
void uart2_tx_init(void);

int main(void)
{
	uart2_tx_init();

	while(1)
	{
		uart2_write(USART2,'Y');
	}

}


void uart2_tx_init(void)
{
	//1--------------Configure the UART pin
	//enable clock access to gpio a for pa2 as TX line
	RCC->AHB2ENR |= GPIOAEN;
	// set PA2 as Alternate function mode/ tpye moder in reference manual
	GPIOA->MODER |= (1U<<5);
	GPIOA->MODER &= ~(1U<<4);
	// set alternate function type to UART/ alternate function table page 88 data sheet / see AF7/ set it to Alternate function using reference manual
	GPIOA->AFR[0] |=(1U<<8);   		//[0] means low register of afr if it was 1 then it was high
	GPIOA->AFR[0] |=(1U<<9);
	GPIOA->AFR[0] |=(1U<<10);
	GPIOA->AFR[0] &=~(1U<<11);


	//2--------------configure the uart module
	// Enable clock access to usart 2
	RCC->APB1ENR1 |= UART2EN;
	// configure baud rate
	uart_set_baudrate(USART2 , APB1_CLK , 115200);
	//configure transfer direction  //open refernce manual search usart_cr1/ t
	USART2->CR1 = CR1_TE;
	// Enable uart module
	USART2->CR1 |= CR1_UE;
}

static void uart2_write(USART_TypeDef*USARTx,uint8_t ch)
{
	//wait for transmit data register to be empty
	while(!(USART2->ISR & ISR_TXE)){}
	//transmit value
	USART2->TDR = (ch & 0XFF );
}


static void uart_set_baudrate(USART_TypeDef*USARTx,uint32_t periphClk, uint32_t Baudrate)
{
	USARTx->BRR = compute_uart_div(periphClk,Baudrate);
}

static uint16_t compute_uart_div(uint32_t periphClk, uint32_t Baudrate)
{
	return((periphClk + (Baudrate/2))/Baudrate);
}

