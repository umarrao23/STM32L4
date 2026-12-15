
#include "stm32l4xx.h"
#include <stdint.h>
#include <stdio.h>
#include "uart.h"

#define 	GPIOAEN		(1U<<0)
#define 	UART2EN		(1U<<17)

#define		SYS_FREQ	4000000 	//the defult frquency is 4mhz but weare using this. L4 defult frequency is 4 mhz and F4 is 60 mhz
									// system frequency is the frequency of our MC. What speed our MC is running. when we check the clock tree system frequency is taken and distributed to various parts of the MC
									//
#define 	APB1_CLK	SYS_FREQ
#define		CR1_TE		(1U<<3)
#define		CR1_RE		(1U<<2)

#define 	CR1_UE		(1U<<0)

#define 	ISR_TXE		(1U<<7)
#define 	ISR_RXNE	(1U<<5)


static uint16_t compute_uart_div(uint32_t periphClk, uint32_t Baudrate);
static void uart_set_baudrate(USART_TypeDef*USARTx,uint32_t periphClk, uint32_t Baudrate);
static void uart2_write(USART_TypeDef*USARTx,uint8_t ch);

int __io_putchar(int ch)
{
	uart2_write(USART2,ch);
	return ch;
}

void uart2_rxtx_init(void)
{
	//1--------------Configure the UART pin
	//enable clock access to gpio a for pa2 and PA3 as TX line
	RCC->AHB2ENR |= GPIOAEN;
	// set PA2 as Alternate function mode/ tpye moder in reference manual
	GPIOA->MODER |= (1U<<5);
	GPIOA->MODER &= ~(1U<<4);
	// set pa3 as alternate function mode
	GPIOA->MODER |= (1U<<7);
	GPIOA->MODER &= ~(1U<<6);

	//(this is for PA2) set alternate function type to UART/ alternate function table page 88 data sheet / see AF7/ set it to Alternate function using reference manual
	GPIOA->AFR[0] |=(1U<<8);   		//[0] means low register of afr if it was 1 then it was high
	GPIOA->AFR[0] |=(1U<<9);
	GPIOA->AFR[0] |=(1U<<10);
	GPIOA->AFR[0] &=~(1U<<11);

	// set PA3 as Alternate function mode/ tpye moder in reference manual
	GPIOA->AFR[0] |=(1U<<12);
	GPIOA->AFR[0] |=(1U<<13);
	GPIOA->AFR[0] |=(1U<<14);
	GPIOA->AFR[0] &=~(1U<<15);

	// set alternate function type to UART

	//2--------------configure the uart module
	// Enable clock access to usart 2
	RCC->APB1ENR1 |= UART2EN;
	// configure baud rate
	uart_set_baudrate(USART2 , APB1_CLK , 115200);
	//configure transfer direction  //open refernce manual search usart_cr1/ t
	USART2->CR1 = CR1_TE | CR1_RE; //transmitter enabled
	// enable receiver// search USART_CR1 / enable recver enable bit which is 2

	// Enable uart module
	USART2->CR1 |= CR1_UE;
}

char uart2_read(USART_TypeDef*USARTx) //search (USART_ISR) in ref menu
{
	//wait for receive data register not empty flag (RXNE)
	while(!(USARTx->ISR & ISR_RXNE)){}
	// read the content of received data register
	return USARTx->RDR;
}


static void uart2_write(USART_TypeDef*USARTx,uint8_t ch)
{
	//wait for transmit data register to be empty
	while(!(USARTx->ISR & ISR_TXE)){}
	//transmit value
	USARTx->TDR = (ch & 0XFF );
}


static void uart_set_baudrate(USART_TypeDef*USARTx,uint32_t periphClk, uint32_t Baudrate)
{
	USARTx->BRR = compute_uart_div(periphClk,Baudrate);
}

static uint16_t compute_uart_div(uint32_t periphClk, uint32_t Baudrate)
{
	return((periphClk + (Baudrate/2))/Baudrate);
}
