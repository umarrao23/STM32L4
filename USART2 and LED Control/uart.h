/*
 * uart.h
 *
 *  Created on: 22-Nov-2026
 *      Author: Umar
 */
#include 	"stm32l4xx.h"
#ifndef UART_H_
#define UART_H_

void uart2_tx_init(void);
char uart2_read(USART_TypeDef*USARTx);
void uart2_rxtx_init(void);

#endif /* UART_H_ */
