/*
 * PC0-i2c3 SCL
 * PC1-i2c3 SDA
 * PA0-mpu6050 INT
 * PA5 -user LED LD2
 * PA2 -USART2 TX
 *
 * System clock: 4 MHz
 */

#include "motion.h"
#include "stm32l4xx.h"
#include "i2c.h"
#include <stdio.h>



//sensor addresses and gpio  pin
#define MPU_ADDR          0x68U
#define INT_PIN           (1U << 0)
#define LED_PIN           (1U << 5)
#define SAMPLE_MS         20U
#define ACTIVE_DELTA      1000
#define WAKE_THRESHOLD    4U


//mpu6050 register addresses
//-------------------------------

enum
{
    CONFIG          = 0x1A,
    ACCEL_CONFIG    = 0x1C,
    MOT_THR         = 0x1F,
    MOT_DUR         = 0x20,
    INT_PIN_CFG     = 0x37,
    INT_ENABLE      = 0x38,
    INT_STATUS      = 0x3A,
    ACCEL_XOUT_H    = 0x3B,
    PWR_MGMT_1      = 0x6B,
    PWR_MGMT_2      = 0x6C,
    WHO_AM_I        = 0x75,
    MOTION_BIT      = 0x40
};

//step 1:configure timer,led and external wake up pin
//----------------------------------------------------
static void setup_timer_led_and_wake_pin(void)
{
    //enable clock access to GPIOA
	RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    //enable clock access to TIM2 and power controller
	RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN | RCC_APB1ENR1_PWREN;

    //enable clock access to SYSCFG
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    (void)RCC->APB2ENR;

    //disable systick to prevent periodic wakeups
    SysTick->CTRL = 0;
    SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;

    //select MSI clock after waking from Stop mode
    RCC->CFGR &= ~RCC_CFGR_STOPWUCK;

    // configure TIM2-------------

    //disable timer
    TIM2->CR1 = 0;

    //disable timer interrupts
    TIM2->DIER = 0;


    //set prescaler,4 mhz/4000=1000 Hz,one count every ms
    TIM2->PSC = 4000U - 1U;

    //set maximum auto reload value
    TIM2->ARR = UINT32_MAX;

    //update timer registers
    TIM2->EGR = TIM_EGR_UG;

    //clear timer status register
    TIM2->SR = 0;

    //enable timer
    TIM2->CR1 = TIM_CR1_CEN;

    //configure PA0 and PA5--------------------------

    //enable pull-down resistor on pa0
    GPIOA->PUPDR = (GPIOA->PUPDR & ~3U) | 2U;

    //configure pa5 as push pull output
    GPIOA->OTYPER &= ~LED_PIN;

    //configure pa0 as input
    //configure pa5 as output
    GPIOA->MODER = (GPIOA->MODER & ~(3U | (3U << 10))) | (1U << 10);

    //turn ON user LED
    GPIOA->BSRR = LED_PIN;

    //configure EXTI0----------------
    //connect pa0 to external interrupt/event line 0
    SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI0;

    //disable interrupt mode
    EXTI->IMR1 &= ~INT_PIN;

    //initially disable event mode
    EXTI->EMR1 &= ~INT_PIN;

    //disable falling edge detection
    EXTI->FTSR1 &= ~INT_PIN;

    //enable rising edge detection
    EXTI->RTSR1 |= INT_PIN;

    //clear pending flag
    EXTI->PR1 = INT_PIN;
}



//step 2: read elapsed time in ms
//------------------------------------------
uint32_t motion_ms(void)
{
    return TIM2->CNT;
}

//step 3:millisecond delay using TIM2
//-------------------------------------
static void wait_ms(uint32_t duration)
{
    uint32_t start = motion_ms();
    while ((uint32_t)(motion_ms() - start) < duration)
    {
    }
}

//step 4: Error indication using LED and UART
//-----------------------------------------------------------

static void fault(const char *message)
{
    //display error message on serial terminal
    printf("%s\r\n", message);
    fflush(stdout);

    //continuously blink led when an error occurs
    for (;;)
    {
        //turn on led
        GPIOA->BSRR = LED_PIN;
        wait_ms(150U);

        //turn off led
        GPIOA->BSRR = LED_PIN << 16;
        wait_ms(150U);
    }
}



//step 5: check i2c communication and timeout
//--------------------------------------------
static void bus_wait(uint32_t mask, uint32_t expected)
{
    uint32_t start = motion_ms();
    for (;;)
    {
        uint32_t status = I2C3->ISR;
        //check for i2c communication errors

        if (status & (I2C_ISR_NACKF | I2C_ISR_BERR |I2C_ISR_ARLO | I2C_ISR_OVR))
        {
            fault("I2C error. Check power, address, PC0 and PC1.");
        }

        //check whether expected flag is set
        if ((status & mask) == expected)
        {
            return;
        }

        //check for timeout after 10 ms
        if ((uint32_t)(motion_ms() - start) >= 10U)
        {
            fault("I2C timeout. Check SCL, SDA and pull-ups.");
        }
    }
}

// step 6: read multiple MPU6050 registers together
//-------------------------------------------------

static void read_block(uint8_t reg,
                       uint8_t *data,
                       uint32_t count)
{
    //wait until i2c bus is free
    bus_wait(I2C_ISR_BUSY, 0);

    // clear previous STOP flag
    I2C3->ICR = I2C_ICR_STOPCF;

    //send slave address in write mode
    //number of bytes=1
    //generate START condition

    I2C3->CR2 = (MPU_ADDR << 1) | (1U << 16) | I2C_CR2_START;

    //wait until transmitter is ready
    bus_wait(I2C_ISR_TXIS, I2C_ISR_TXIS);


    //send register address
    I2C3->TXDR = reg;

    //wait until transfer is complete

    bus_wait(I2C_ISR_TC, I2C_ISR_TC);

    //configure I2C in read mode
    //generate repeated start condition
    //automatically generate stop after receiving data
    I2C3->CR2 = (MPU_ADDR << 1) | (count << 16) | I2C_CR2_RD_WRN |I2C_CR2_AUTOEND | I2C_CR2_START;

    //receive multiple bytes
    for (uint32_t i = 0; i < count; ++i)
    {
        //wait until receive register contains data
        bus_wait(I2C_ISR_RXNE, I2C_ISR_RXNE);


        //read received data
        data[i] = (uint8_t)I2C3->RXDR;
    }

    //wait for stop condition
    bus_wait(I2C_ISR_STOPF, I2C_ISR_STOPF);


    //Clear stop flag
    I2C3->ICR = I2C_ICR_STOPCF;
}

//step 7:combine high and low acceleration bytes
//-----------------------------------------------

static int16_t signed_axis(const uint8_t *b)
{
    return (int16_t)(((uint16_t)b[0] << 8) | b[1]);
}


//step 8: Read acceleration from x, y and z axes
//-----------------------------------------------------------

MotionSample motion_read_xyz(void)
{
    static uint32_t previous;

    // Wait until 20 milliseconds have passed
    // Sampling frequency = 50 Hz
    while ((uint32_t)(motion_ms() - previous) < SAMPLE_MS)
    {
    }

    //update previous sampling time
    previous = motion_ms();

    //create array to store six acceleration bytes
    uint8_t b[6];

    //read registers 0x3B to 0x40
    read_block(ACCEL_XOUT_H, b, 6U);

    //combine high and low bytes of each axis
    return (MotionSample)
    {
        signed_axis(b),
        signed_axis(b + 2),
        signed_axis(b + 4)
    };
}

// STEP 9: Detect movement
//----------------------------

bool motion_changed(MotionSample sample,
                    MotionSample reference)
{
    // calculate difference in X-axis acceleration
    int32_t dx = (int32_t)sample.x - reference.x;

    //   calculate difference in Y-axis acceleration
    int32_t dy = (int32_t)sample.y - reference.y;

    //calculate difference in Z-axis acceleration
    int32_t dz = (int32_t)sample.z - reference.z;

    // check whther any axis exceds movement threshold
    return dx >= ACTIVE_DELTA || dx <= -ACTIVE_DELTA || dy >= ACTIVE_DELTA || dy <= -ACTIVE_DELTA || dz >= ACTIVE_DELTA || dz <= -ACTIVE_DELTA;
}

// STEP 10: Convert raw acceleration into g units
//-----------------------------------------------

static void print_axis(int32_t raw)
{
    // Get absolute magnitude
    uint32_t magnitude = (uint32_t)(raw < 0 ? -raw : raw);

    // Convert raw acceleration into hundredths of g
    // Sensitivity = 16384 LSB/g at +/-2g

    uint32_t value = (100U * magnitude + 8192U) / 16384U;

    // Display positive and negative acceleration
    printf("%c%lu.%02lu", (raw < 0 && value) ? '-' : '+',(unsigned long)(value / 100U), (unsigned long)(value % 100U));
}

//step 11:display acceleration through UART2
//---------------------------------------------

void motion_print(MotionSample sample)
{
    static uint32_t last_print;
    //read current time
    uint32_t now = motion_ms();

    //print readings once every second
    if ((uint32_t)(now - last_print) < 1000U)
    {
        return;
    }

    //update last printing time
    last_print = now;

    //print xaxis acceleration
    printf("AX=");
    print_axis(sample.x);

    // print y axis acceleration
    printf(" AY=");
    print_axis(sample.y);

    //print z axis acceleration
    printf(" AZ=");
    print_axis(sample.z);
    printf(" g\r\n");
    fflush(stdout);
}


// step 12 write data to MPU6050
//--------------------------------

static void write_reg(uint8_t reg, uint8_t value)
{
    // Use your existing i2c.c function
    i2c3_write_byte(MPU_ADDR, reg, value);
}

// STEP 13:read mpu6050 interrupt status
//-------------------------------------------

static uint8_t interrupt_status(void)
{
    //Using our existing i2c.c function
    return i2c3_read_byte(MPU_ADDR, INT_STATUS);
}

//Step 14:configure mpu6050 active mode
//-----------------------------------------

static void active_mode(void)
{
    //disable MPU6050 interrupts
    write_reg(INT_ENABLE, 0);

    //enable continuous accelerometer operation
    //disable temperature sensor
    write_reg(PWR_MGMT_1, 0x08);

    //disable x,y and z gyroscope axes
    write_reg(PWR_MGMT_2, 0x07);

    //Configuring accelerometer range to +/-2g
    //reset motion high-pass filter

    write_reg(ACCEL_CONFIG, 0);

    //configure accelerometer low pass filter
    write_reg(CONFIG, 0x04);

    // clear Previous interrupt status
    (void)interrupt_status();

    //allow sensor to stabilize
    wait_ms(50U);
}


//Step 15: initialize motion detection system
//-------------------------------------------

void motion_init(void)
{
    //initialize timer,led and wake up pin
    setup_timer_led_and_wake_pin();

    //wait for sensor power up
    wait_ms(100U);

    //read mpu6050 identification register
    uint8_t id;
    read_block(WHO_AM_I, &id, 1U);

    //verify MPU6050 identification

    if (id != 0x68U)
    {
        fault("Unexpected WHO_AM_I. Check your MPU6050.");
    }

    //reset MPU6050
    write_reg(PWR_MGMT_1, 0x80);
    wait_ms(100U);

    //configure MPU6050 active mode
    active_mode();

    // Configure MPU6050 interrupt pin
    //---------------------------------------

    //active HIGH
    //remain HIGH until INT_STATUS register is read

    write_reg(INT_PIN_CFG, 0x20);

    // Test INT pin connection
    //------------------------

    //temporarily enable data ready interrupt
    write_reg(INT_ENABLE, 1);
    wait_ms(20U);

    //check whether PA0 becomes HIGH
    bool high = (GPIOA->IDR & INT_PIN) != 0U;

    //disable data-ready interrupt
    write_reg(INT_ENABLE, 0);

    //clear interrupt status
    (void)interrupt_status();
    wait_ms(2U);

    //verify that PA0 returned LOW
    if (!high || (GPIOA->IDR & INT_PIN))
    {
        fault("INT test failed. Check MPU INT to PA0 (A0), then reset.");
    }

    printf("INT wire OK. Active.\r\n");
    fflush(stdout);
}

//Step 16: Enter sleep mode and wait for movement
//-----------------------------------------------

void motion_wait_for_movement(void)
{
    //configure MPU6050 motion detection
    //----------------------------------

    // configure sensor bandwidth
    write_reg(CONFIG, 0);
    wait_ms(10U);

    //set motion detection threshold
    write_reg(MOT_THR, WAKE_THRESHOLD);

    //set motion detection duration
    write_reg(MOT_DUR, 1);

    //clear previous interrupt status
    (void)interrupt_status();

    //enable motion detection interrupt
    write_reg(INT_ENABLE, MOTION_BIT);

    //hold current acceleration as reference
    write_reg(ACCEL_CONFIG, 0x07);
    wait_ms(2U);

    //configure mpu6050 low-power mode
    //---------------------------------

    //configure low power sampling frequency to 20 Hz
    //disable all gyroscope axes
    write_reg(PWR_MGMT_2, 0x87);

    //enable cycle mode
    //disable temperature sensor
    //keep sleep bit clear
    write_reg(PWR_MGMT_1, 0x28);

    //display sleep message
    printf("Idle. Entering Stop 1. Tilt the sensor to wake.\r\n");
    fflush(stdout);

    //wait until uart transmission is complete
    while (!(USART2->ISR & USART_ISR_TC))
    {
    }

    //turn off user led
    //----------------

    GPIOA->BSRR = LED_PIN << 16;

    //configure STM32 Stop 1 mode
    //---------------------------

    PWR->CR1 = (PWR->CR1 & ~PWR_CR1_LPMS) | PWR_CR1_LPMS_STOP1;

    //clear pending exti flag
    EXTI->PR1 = INT_PIN;

    //enable EXTI event on pa0
    EXTI->EMR1 |= INT_PIN;

    //clear previously stored event
    __SEV();
    __WFE();

    // Enter Stop 1 mode
    //------------------

    for (;;)
    {
        //enable deep sleep
        SCB->SCR |= SCB_SCR_SLEEPDEEP_Msk;

        //complete previous memory operations
        __DSB();

        //wait until mpu6050 INT pin becomes high
        while ((GPIOA->IDR & INT_PIN) == 0U)
        {
            //wait for event
            __WFE();
            __ISB();
        }

        //stm32 wakes up
        //---------------

        //disable deep sleep
        SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk;
        __ISB();


        //check whether movement caused wake up
        if (interrupt_status() & MOTION_BIT)
        {
            break;
        }

        //checking for incorrectly held high signal
        if (GPIOA->IDR & INT_PIN)
        {
            fault("INT stuck high. Check PA0.");
        }
    }

    //restore normal operation
    //-------------------------

    //disable EXTI event
    EXTI->EMR1 &= ~INT_PIN;

    //clear pending EXTI flag
    EXTI->PR1 = INT_PIN;

    //turn ON user LED
    GPIOA->BSRR = LED_PIN;

    //restore MPU6050 active mode
    active_mode();

    //display wake-up message
    printf("Motion detected. Active again.\r\n");
    fflush(stdout);
}

