/*
 * i2c.h
 *
 *      Author: umar_
 */

#ifndef I2C_H_
#define I2C_H_

#include "stm32l4xx.h"

#define SLAVE_OWN_ADDRESS 		0x5A

void i2c1_slave_config(void);
void i2c3_master_config(void);
uint32_t i2c1_get_address_matchcode(void);
void i2c3_write_byte(uint8_t saddr, uint8_t reg, uint8_t data);
uint8_t i2c3_read_byte(uint8_t saddr, uint8_t reg);

#endif /* I2C_H_ */
