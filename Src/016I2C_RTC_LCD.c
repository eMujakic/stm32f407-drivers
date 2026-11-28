 /***************************************************************************
 * @file		016I2C_RTC_LCD.c
 * @author		ernad
 * @date 		Nov 23, 2026
 * @brief		Reads time and date from a DS1307 over I2C1 and displays
 *				data on 16x2 LCD using a 4-bit parallel interface.
 *
 * @details
 * Initialises I2C1 on PB6 (SCL) and PB7 (SDA), and configures PD0-PD6 for
 * LCD control and data signals. Sets the RTC to a predefined time and
 * date at startup and displays the RTC values approximately every second.
 *
 * @note		External pull-up resistors are required on SCL and SDA, 
 *				as internal pull-ups are disabled.
 ***************************************************************************/

#include <stdio.h>
#include<string.h>

#include "stm32f407xx.h"
#include "ds1307.h"
#include "lcd1602.h"

#define I2C1_AF_MODE    GPIO_AF4
#define I2C1_PORT       GPIOB

#define I2C1_SCL_PIN    GPIO_PIN_6
#define I2C1_SDA_PIN    GPIO_PIN_7

#define LCD_PORT        GPIOD

#define LCD_PIN_RS      GPIO_PIN_0
#define LCD_PIN_RW      GPIO_PIN_1
#define LCD_PIN_EN      GPIO_PIN_2

#define LCD_PIN_D4      GPIO_PIN_3
#define LCD_PIN_D5      GPIO_PIN_4
#define LCD_PIN_D6      GPIO_PIN_5
#define LCD_PIN_D7      GPIO_PIN_6


// ====================== GLOBAL VARIABLES ======================

// Global I2C1 handle
I2C_handle_t i2c1;

// global LCD handle
lcd1602_config_t lcd_config;

// ====================== END-GLOBAL VARIABLES ======================

// Initializes GPIO pins for I2C1 peripheral
static void gpio_init_i2c()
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

static void gpio_init_lcd()
{
    GPIO_handle_t gpio_lcd;
    GPIO_ConfigInit(&gpio_lcd.GPIO_PinConfig);

    gpio_lcd.pGPIOx                 = LCD_PORT;
    gpio_lcd.GPIO_PinConfig.mode    = GPIO_MODE_OUT;
    gpio_lcd.GPIO_PinConfig.outType = GPIO_OTYPE_PP;
    gpio_lcd.GPIO_PinConfig.speed   = GPIO_SPEED_HIGH;
    gpio_lcd.GPIO_PinConfig.puPdCtl = GPIO_NO_PUPD;

    // rs pin
    gpio_lcd.GPIO_PinConfig.pinNumber = LCD_PIN_RS;
    GPIO_Init(&gpio_lcd);
    GPIO_WritePin(LCD_PORT, LCD_PIN_RS, 0U);

    // rw pin
    gpio_lcd.GPIO_PinConfig.pinNumber = LCD_PIN_RW;
    GPIO_Init(&gpio_lcd);
    GPIO_WritePin(LCD_PORT, LCD_PIN_RW, 0U);

    // en pin
    gpio_lcd.GPIO_PinConfig.pinNumber = LCD_PIN_EN;
    GPIO_Init(&gpio_lcd);
    GPIO_WritePin(LCD_PORT, LCD_PIN_EN, 0U);

    // d4 pin
    gpio_lcd.GPIO_PinConfig.pinNumber = LCD_PIN_D4;
    GPIO_Init(&gpio_lcd);
    GPIO_WritePin(LCD_PORT, LCD_PIN_D4, 0U);
    
    // d5 pin
    gpio_lcd.GPIO_PinConfig.pinNumber = LCD_PIN_D5;
    GPIO_Init(&gpio_lcd);
    GPIO_WritePin(LCD_PORT, LCD_PIN_D5, 0U);

    // d6 pin
    gpio_lcd.GPIO_PinConfig.pinNumber = LCD_PIN_D6;
    GPIO_Init(&gpio_lcd);
    GPIO_WritePin(LCD_PORT, LCD_PIN_D6, 0U);

    // d7 pin
    gpio_lcd.GPIO_PinConfig.pinNumber = LCD_PIN_D7;
    GPIO_Init(&gpio_lcd);
    GPIO_WritePin(LCD_PORT, LCD_PIN_D7, 0U);
}

// Initialize I2C1 peripheral
static void i2c1_init()
{
    i2c1.pI2Cx = I2C1;
    I2C_ConfigInit(&i2c1.I2C_Config); // initialize config struct to safe defaults

    status_t status = I2C_Init(&i2c1);
    printf("I2C_Init Status: %d\n", status);
}

// initialize LCD
static void lcd_setup()
{
    lcd_config.rs.pGPIOx        = LCD_PORT;
    lcd_config.rs.pin           = LCD_PIN_RS;

    lcd_config.rw.pGPIOx        = LCD_PORT;
    lcd_config.rw.pin           = LCD_PIN_RW;

    lcd_config.en.pGPIOx        = LCD_PORT;
    lcd_config.en.pin           = LCD_PIN_EN;

    lcd_config.data[0].pGPIOx   = LCD_PORT;
    lcd_config.data[0].pin      = LCD_PIN_D4;

    lcd_config.data[1].pGPIOx   = LCD_PORT;
    lcd_config.data[1].pin      = LCD_PIN_D5;

    lcd_config.data[2].pGPIOx   = LCD_PORT;
    lcd_config.data[2].pin      = LCD_PIN_D6;

    lcd_config.data[3].pGPIOx   = LCD_PORT;
    lcd_config.data[3].pin      = LCD_PIN_D7;

    lcd_init(&lcd_config);
}

// basic busy-waiting helper function in milliseconds
static void mdelay(uint32_t val)
{
    uint32_t n = val * 1334;
	for(volatile uint32_t i = 0; i < n; i++);
}

int main(void)
{
	gpio_init_i2c();
    gpio_init_lcd();
	i2c1_init();
    lcd_setup();

    lcd_init(&lcd_config);

    RTC_time_t time = { .am_pm = DS1307_PM,
                        .hours = 11,
                        .minutes = 59,
                        .seconds = 50,
                        .time_format = DS1307_FORMAT_12_HR
    };

    RTC_date_t date = { .day = SUNDAY,
                        .date = 31U,
                        .month = 12U,
                        .year = 2026
    };

    ds1307_status_t status;

    char time_str[17];
    char date_str[16];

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
        mdelay(1000); // roughly 1 second using HSI at 16MHz

        // get time
        status = ds1307_get_time(&time, &i2c1);
        if (status != DS1307_OK)
            printf("Error Detected during ds1307_get_time(): %d\n", status);

        // get date
        status = ds1307_get_date(&date, &i2c1);
        if (status != DS1307_OK)
            printf("Error Detected during ds1307_get_date(): %d\n", status);

        // print time
        snprintf(time_str, sizeof(time_str), "%d:%d:%d", time.hours, time.minutes, time.seconds);
        if (time.am_pm == DS1307_AM)
            strncat(time_str, " AM", 3U);
        else
            strncat(time_str, " PM", 3U);

        lcd_clear_line(&lcd_config, LCD1602_LINE_START_0);
        lcd_set_cursor(&lcd_config, LCD1602_LINE_START_0);
        lcd_print(&lcd_config, (uint8_t*)time_str);


        // print date
        snprintf(date_str, sizeof(date_str), "%d/%d/%d", date.month, date.date, date.year);
        lcd_clear_line(&lcd_config, LCD1602_LINE_START_1);
        lcd_set_cursor(&lcd_config, LCD1602_LINE_START_1);
        lcd_print(&lcd_config, (uint8_t*)date_str);
	}

	return 0;
}
