/*
 * lcd1602.h
 *
 *  Created on: Nov 23, 2026
 *      Author: ernad
 */

#ifndef INC_LCD1602_H_
#define INC_LCD1602_H_

#include "stm32f407xx.h"

// ====================== Line-Length Macro ======================
#define LCD1602_LINE_LEN                16U

// ====================== Command-Codes Enum ======================
typedef enum
{
    LCD1602_CMD_CLEAR_DISPLAY           = 0x01U,
    LCD1602_CMD_RETURN_HOME             = 0x02U,
    LCD1602_CMD_DISPLAY_ON_CURSOR_ON    = 0x0EU,
    LCD1602_CMD_DISPLAY_ON_CURSOR_OFF   = 0x0CU,
    LCD1602_CMD_4DL_2N_5X8F             = 0x28U,
    LCD1602_CMD_INC_CURSOR              = 0x06U,
    LCD1602_CMD_SET_CURSOR              = 0x80U,
} lcd1602_cmd_t;

// ====================== Cursor-Position Macros ======================
#define LCD1602_LINE_START_0            0x00U 
#define LCD1602_LINE_START_1            0x40U

// ====================== Status Enum ======================
typedef enum
{
    LCD1602_OK              = 0U,
    LCD1602_INVALID_PARAM   = 1U,
    LCD1602_ERROR           = 2U,
} lcd1602_status_t;

// ====================== Pin Struct ======================
typedef struct
{
    GPIO_reg_t          *pGPIOx;
    GPIO_pin_number_t   pin;
} lcd1602_pin_t;

// ====================== Config Struct ======================
typedef struct
{
    lcd1602_pin_t rs;
    lcd1602_pin_t rw;
    lcd1602_pin_t en;

    lcd1602_pin_t data[4]; // [D4, D5, D6, D7]
} lcd1602_config_t;

/*********************************************************************************
 * 							APIs supported by this driver
 * 					Check function definitions for more information
 *********************************************************************************/

// Performs initialization sequence for LCD.
lcd1602_status_t lcd_init(lcd1602_config_t *config);

// Sends a command to the LCD driver module.
lcd1602_status_t lcd_send_cmd(lcd1602_config_t *config, uint8_t cmd);

// Writes a data byte to the LCD in 4-bit mode.
lcd1602_status_t lcd_send_data(lcd1602_config_t *config, uint8_t data);

// Prints a null-terminated string starting at the current cursor position.
lcd1602_status_t lcd_print(lcd1602_config_t *config, uint8_t *data);

// Sets the LCD's cursor to the specified DDRAM address.
lcd1602_status_t lcd_set_cursor(lcd1602_config_t *config, uint8_t pos);

// Clears the LCD's display and returns cursor to home.
lcd1602_status_t lcd_clear_display(lcd1602_config_t *config);

// Clears one visible LCD line by writing spaces.
lcd1602_status_t lcd_clear_line(lcd1602_config_t *config, uint8_t line);

#endif /* INC_LCD1602_H_ */
