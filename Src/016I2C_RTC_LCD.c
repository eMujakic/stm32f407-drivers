 /***************************************************************************
 * @file		016I2C_RTC_LCD.c
 * @author		ernad
 * @date 		Nov 23, 2026
 * @brief		TODO
 *
 * @details
 * TODO
 *
 * @note		TODO
 ***************************************************************************/

#include <stdio.h>

#include "stm32f407xx.h"
#include "ds1307.h"

#define I2C1_AF_MODE    GPIO_AF4
#define I2C1_PORT       GPIOB

#define I2C1_SCL_PIN    GPIO_PIN_6
#define I2C1_SDA_PIN    GPIO_PIN_7

#define MY_ADDR         0x61U

// ====================== GLOBAL VARIABLES ======================

// Global I2C1 handle
I2C_handle_t i2c1;

// ====================== END-GLOBAL VARIABLES ======================

// Initialize I2C1 peripheral
static void i2c1_init()
{
    i2c1.pI2Cx = I2C1;
    I2C_ConfigInit(&i2c1.I2C_Config); // initialize config struct to safe defaults

    i2c1.I2C_Config.I2C_DeviceAddr = MY_ADDR;

    status_t status = I2C_Init(&i2c1);
    printf("I2C_Init Status: %d\n", status);
}

// basic busy-waiting helper function
static void delay(uint32_t val)
{
	for(volatile uint32_t i = 0; i < val; i++);
}

int main(void)
{
	return 0;
}
