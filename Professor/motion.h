/*
 * motion.h
 *
 * Author: Umar Wahid
 */

#ifndef MOTION_H_
#define MOTION_H_

#include <stdint.h>
#include <stdbool.h>


// Structure to store X, Y and Z acceleration

typedef struct
{
    int16_t x;
    int16_t y;
    int16_t z;

} MotionSample;


// Function declarations

void motion_init(void);

uint32_t motion_ms(void);

MotionSample motion_read_xyz(void);

bool motion_changed(MotionSample sample,
                    MotionSample reference);

void motion_print(MotionSample sample);

void motion_wait_for_movement(void);


#endif /* MOTION_H_ */
