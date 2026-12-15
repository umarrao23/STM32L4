#include "button.h"
#include "stm32l4xx.h"


#define BUTTON_PIN    (1U << 13)



//initialize USER button PC13
//----------------------------------------

void button_init(void)
{
    // Enable clock access to GPIOC
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOCEN;
    (void)RCC->AHB2ENR;


    //set PC13 as input
    GPIOC->MODER &= ~(3U << 26);

    //enable pull-up resistor on PC13
    GPIOC->PUPDR &= ~(3U << 26);
    GPIOC->PUPDR |= (1U << 26);
}



//check whether USER button is pressed
//---------------------------------------------------------------

bool sleep_button_pressed(void)
{
    static bool previous = false;
    static bool stable = false;


    //check whether PC13 is LOW
    bool down = (GPIOC->IDR & BUTTON_PIN) == 0U;


    //button debouncing
    if (down != previous)
    {
        previous = down;
        return false;
    }


    //prevent repeated detection while holding button
    if (down == stable)
    {
        return false;
    }

    stable = down;
    return down;
}
