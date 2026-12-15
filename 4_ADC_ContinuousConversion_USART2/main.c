//-------------------------------------------------------------------------------------------
// Title        : ADC Continuous Conversion and USART2 Data Transmission
// Author       : Umar Wahid
// Board        : STM32L476RG Nucleo
// IDE          : STM32CubeIDE 1.18.1
// Created      : 23rd November 2026
// Files        : main.c, adc.c, adc.h, uart.c, uart.h
//
// Operation
//   - Initialize ADC1 and USART2.
//   - Read analog input from PA4 using ADC1 Channel 9.
//   - Continuously convert analog signals into digital values.
//   - Transmit sensor readings to the computer through USART2.
//   - Display sensor readings on RealTerm.
//
// Pin Configuration
//   PA4  - ADC1 Channel 9 (Analog input)
//   PA2  - USART2_TX
//
// Configuration
//   System clock       : 4 MHz
//   ADC clock          : 2 MHz
//   ADC resolution     : 12-bit
//   ADC mode           : Continuous conversion
//   Programming method : Register-level programming
//   USART2             : 115200 baud
//   Serial terminal    : RealTerm
//-------------------------------------------------------------------------------------------#include <stdint.h>



#include <stdio.h>
#include "stm32l4xx.h"
#include "uart.h"
#include "adc.h"

int sensor_value;
void pseudo_dly(void);

int main(void)
{
	pa4_adc1_init();
	pseudo_dly();
	start_conversion();
	uart2_tx_init();


    while (1)
    {
    	sensor_value = adc_read();
    	printf("sensor value : %d\n\r",sensor_value);
    }
}

void pseudo_dly(void)
{
	int x;
	for (int i=0; i<8000;i++){
		x++;
	}
}






