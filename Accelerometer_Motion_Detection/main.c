// Title        :MPU6050 i2c motion detection,push button sleep,motion wake up and usart.
// Author       :Umar Wahid
// Board        :STM32L476RG Nucleo
// IDE          :Stm32 cubeIDE 1.18.1
// Created      :October 21, 2026
// File         :main.c
//
// Operation
//   -Read x,y and z acceleration over I2C3 and print the values over USART2
//   -Toggle LD2 every 500 ms while the board is awake
//   -Restart the 60-second inactivity timer whenever motion is detected.
//   -Enter sleep after 60 seconds without motion or when the user presses B1.
//   -Give B1 priority if a button press and motion occur at the same time.
//   -Wake on the MPU6050 interrupt take a new reference sample and restart both timers.
//
// Pin:
//   PC0  - I2C3_SCL
//   PC1  - I2C3_SDA
//   PA2  - USART2_TX
//   PA0  - MPU6050 INT input for motion wake-up
//   PA5  - Green user led
//   PC13 - Blue user button on board,active low,debounced in software
//
// Configuration
//   System clock    : 4 MHz internal clock
//   I2C3            : Master,Standard-mode,GPIO pull-ups enabled
//   MPU6050 address : 0x68
//   USART2          : 115200 baud, 8 data bits, no parity, 1 stop bit
//-------------------------------------------------------------------------------------------




#include <stdint.h>
#include <stdio.h>
#include "stm32l4xx.h"
#include "uart.h"
#include "i2c.h"
#include "motion.h"
#include "button.h"


#define IDLE_MS      60000U
#define BLINK_MS     500U


int main(void)
{
    //initialize uart2
	uart2_tx_init();


    //initialize i2c3
    i2c3_master_config();


    //initialize motion detection
    motion_init();


    //initialize user button
    button_init();


    //store initial acce
    MotionSample reference = motion_read_xyz();


    //store initial time
    uint32_t last_motion = motion_ms();
    uint32_t last_blink = last_motion;


    while (1)
    {
        //read accleration
        MotionSample sample = motion_read_xyz();


        //read current time
        uint32_t now = motion_ms();


        //checking for movement
        if (motion_changed(sample, reference))
        {
            reference = sample;
            last_motion = now;
        }


        //checking for button press or60 seconds inactivity
        if (sleep_button_pressed() ||
            (uint32_t)(now - last_motion) >= IDLE_MS)
        {
            //enter sleep mode
            motion_wait_for_movement();


            //update accleration after waking up
            reference = motion_read_xyz();


            //restart timers
            last_motion = motion_ms();
            last_blink = last_motion;
            continue;
        }


        //blink ld2 every 500 ms

        if ((uint32_t)(now - last_blink) >= BLINK_MS)
        {
            GPIOA->ODR ^= (1U << 5);

            last_blink = now;
        }


        //Display acceleration readings
        motion_print(sample);
    }
}
