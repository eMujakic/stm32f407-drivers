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

// ====================== GLOBAL VARIABLES ======================

// Global I2C1 handle
I2C_handle_t i2c1;

// ====================== END-GLOBAL VARIABLES ======================

// Initializes GPIO pins for I2C1 peripheral
static void gpio_init()
{
    GPIO_handle_t gpio_i2c1;
    GPIO_ConfigInit(&gpio_i2c1.GPIO_PinConfig);

    gpio_i2c1.pGPIOx = I2C1_PORT;
    gpio_i2c1.GPIO_PinConfig.mode           = GPIO_MODE_ALTFN;  // alternate-functionality mode
	gpio_i2c1.GPIO_PinConfig.outType        = GPIO_OTYPE_OD;    // open-drain
	gpio_i2c1.GPIO_PinConfig.puPdCtl        = GPIO_NO_PUPD;     // no internal pull-up/down
	gpio_i2c1.GPIO_PinConfig.speed          = GPIO_SPEED_HIGH;
    gpio_i2c1.GPIO_PinConfig.altFuncMode    = I2C1_AF_MODE;     // set AF mode to I2C1

    // SCL
	gpio_i2c1.GPIO_PinConfig.pinNumber      = I2C1_SCL_PIN;
    GPIO_Init(&gpio_i2c1);

    // SDA
    gpio_i2c1.GPIO_PinConfig.pinNumber      = I2C1_SDA_PIN;
    GPIO_Init(&gpio_i2c1);
}

// Initialize I2C1 peripheral
static void i2c1_init()
{
    i2c1.pI2Cx = I2C1;
    I2C_ConfigInit(&i2c1.I2C_Config); // initialize config struct to safe defaults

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
	gpio_init();
	i2c1_init();

    RTC_time_t time = { .am_pm = DS1307_PM,
                        .hours = 11,
                        .minutes = 59,
                        .seconds = 40,
                        .time_format = DS1307_FORMAT_12_HR
    };

    RTC_date_t date = { .day = SUNDAY,
                        .date = 31U,
                        .month = 12U,
                        .year = 2026
    };

    ds1307_status_t status;

    // set time
    status = ds1307_set_time(&time, &i2c1);
    if (status != DS1307_OK)
            printf("Error Detected during ds1307_set_time(): %d\n", status);

    // set date
    status = ds1307_set_date(&date, &i2c1);
    if (status != DS1307_OK)
            printf("Error Detected during ds1307_set_date(): %d\n", status);

	while(1)
	{
        delay(1333333); // roughly 1 second using HSI at 16MHz

        // get time
        status = ds1307_get_time(&time, &i2c1);
        if (status != DS1307_OK)
            printf("Error Detected during ds1307_get_time(): %d\n", status);

        // get date
        status = ds1307_get_date(&date, &i2c1);
        if (status != DS1307_OK)
            printf("Error Detected during ds1307_get_date(): %d\n", status);

        // print time
        printf("Time: %d:%d:%d", time.hours, time.minutes, time.seconds);
        if (time.time_format == DS1307_FORMAT_12_HR)
        {
            if (time.am_pm == DS1307_AM)
                printf("AM\n");
            else
                printf("PM\n");
        }
        else
            printf("\n");

        // print date
        printf("Date: %d/%d/%d\n\n", date.month, date.date, date.year);
	}

	return 0;
}