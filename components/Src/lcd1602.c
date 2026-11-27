/*
 * lcd1602.c
 *
 *  Created on: Nov 23, 2026
 *      Author: ernad
 */

#include "lcd1602.h"

// ***************************************************************
// ******************* PRIVATE HELPER FUNCTIONS ******************
// ***************************************************************

// basic busy-waiting helper function in milliseconds
static void mdelay(uint32_t val)
{
    uint32_t n = val * 1334;
	for(volatile uint32_t i = 0; i < n; i++);
}

// basic busy-waiting helper function in microseconds
static void udelay(uint32_t val)
{
    uint32_t n = val * 2;
	for(volatile uint32_t i = 0; i < n; i++);
}

static void lcd_pulse_enable(lcd1602_config_t *config)
{
    udelay(10);
    GPIO_WritePin(config->en.pGPIOx, config->en.pin, 1U);
    udelay(10);
    GPIO_WritePin(config->en.pGPIOx, config->en.pin, 0U);
    udelay(75);
}

static void lcd_write_nibble(lcd1602_config_t *config, uint8_t nibble)
{
    for (uint8_t i = 0; i < 4U; i++)
    {
        uint8_t val = (nibble >> i) & 0x1U;
        GPIO_WritePin(config->data[i].pGPIOx, config->data[i].pin, val);
    }
    lcd_pulse_enable(config);
}

// ***************************************************************
// ********************* API IMPLEMENTATIONS *********************
// ***************************************************************

/**************************************************************************
 * @fn		lcd_init
 *
 * @brief	Performs initialization sequence for LCD.
 * 
 * @details
 * Module is initialized in 4-bit, two-line, 5x8 font mode. Clears the 
 * display and enables it with cursor and blink off. Configures cursor
 * increment with no display shift.
 * 
 * @param[in] config    Pointer to LCD config struct.
 *
 * @return	LCD1602_OK: LCD was initialized successfully.
 *          LCD1602_INVALID_PARAM: A null pointer was passed.
 * 
 * @note    GPIO clocks and pins must be coinfigued before calling.
 ***************************************************************************/
lcd1602_status_t lcd_init(lcd1602_config_t *config)
{
    // validate input
    if (!config)
        return LCD1602_INVALID_PARAM;

    // Set control pins to 0
    GPIO_WritePin(config->rs.pGPIOx, config->rs.pin, 0U);
    GPIO_WritePin(config->rw.pGPIOx, config->rw.pin, 0U);
    GPIO_WritePin(config->en.pGPIOx, config->en.pin, 0U);

    mdelay(40); // wait for 40 ms

    lcd_write_nibble(config, 0x3U);
    mdelay(5);

    lcd_write_nibble(config, 0x3U);
    mdelay(1);

    lcd_write_nibble(config, 0x3U);
    mdelay(1);

    lcd_write_nibble(config, 0x2U);

    // function-set cmd
    lcd_send_cmd(config, LCD1602_CMD_4DL_2N_5X8F);

    // display-control cmd
    lcd_send_cmd(config, LCD1602_CMD_DISPLAY_ON_CURSOR_OFF);

    // display-clear cmd
    lcd_send_cmd(config, LCD1602_CMD_CLEAR_DISPLAY);

    // entry-mode cmd
    lcd_send_cmd(config, LCD1602_CMD_INC_CURSOR);

    return LCD1602_OK;
}

/**************************************************************************
 * @fn		lcd_send_cmd
 *
 * @brief	Sends a command to the LCD driver module.
 *
 * @param[in] config    Pointer to LCD config struct.
 * @param[in] cmd		Command-code to send to module.
 *
 * @return	LCD1602_OK: Command was sent successfully.
 *          LCD1602_INVALID_PARAM: A null-pointer was passed.
 ***************************************************************************/
lcd1602_status_t lcd_send_cmd(lcd1602_config_t *config, uint8_t cmd)
{
    // validate pointer
    if (!config)
        return LCD1602_INVALID_PARAM;

    // Set control pins
    GPIO_WritePin(config->rs.pGPIOx, config->rs.pin, 0U);
    GPIO_WritePin(config->rw.pGPIOx, config->rw.pin, 0U);
    GPIO_WritePin(config->en.pGPIOx, config->en.pin, 0U);

    lcd_write_nibble(config, (cmd >> 4U));
    lcd_write_nibble(config, (cmd & 0x0FU));

    if (cmd == LCD1602_CMD_CLEAR_DISPLAY ||
        cmd == LCD1602_CMD_RETURN_HOME)
        mdelay(2);

    return LCD1602_OK;
}

/**************************************************************************
 * @fn		lcd_send_data
 *
 * @brief	Writes a data byte to the LCD in 4-bit mode.
 *
 * @details
 * Writes to the currently selected DDRAM or CGRAM address. The address
 * advances according to the configured entry mode. 
 *
 * @param[in] config    Pointer to LCD config struct.
 * @param[in] data      Data byte to write.
 *
 * @return	LCD1602_OK: The data byte was written successfully.
 *          LCD1602_INVALID_PARAM: config is NULL.
 ***************************************************************************/
lcd1602_status_t lcd_send_data(lcd1602_config_t *config, uint8_t data)
{
    if (!config)
        return LCD1602_INVALID_PARAM;
    
    // Set control pins
    GPIO_WritePin(config->rs.pGPIOx, config->rs.pin, 1U);
    GPIO_WritePin(config->rw.pGPIOx, config->rw.pin, 0U);
    GPIO_WritePin(config->en.pGPIOx, config->en.pin, 0U);

    lcd_write_nibble(config, (data >> 4U));
    lcd_write_nibble(config, (data & 0x0FU));

    return LCD1602_OK;
}

/**************************************************************************
 * @fn		lcd_print
 *
 * @brief	Prints a null-terminated string starting at the current
 *          cursor position.
 *
 * @details
 * The null-terminator is not sent. An empty string sends no data.
 *
 * @param[in] config    Pointer to LCD config struct.
 * @param[in] data      Pointer to a null-terminated string.
 *
 * @return	LCD1602_OK: All characters were successfully sent.
 *          LCD1602_INVALID_PARAM: A null pointer was passed.
 *
 * @note	The LCD must already be initialized. Does not interpret new
 *          lines, limit output to visible columns, or wrap to the next
 *          visible line. Use lcd_set_cursor().
 ***************************************************************************/
lcd1602_status_t lcd_print(lcd1602_config_t *config, uint8_t *data)
{
    if (!config || !data)
        return LCD1602_INVALID_PARAM;
    
    while (*data != '\0')
        lcd_send_data(config, *data++);

    return LCD1602_OK;
}

/**************************************************************************
 * @fn		lcd_set_cursor
 *
 * @brief	Sets the LCD's cursor to the specified DDRAM address.
 *
 * @param[in] config    Pointer to LCD config struct.
 * @param[in] pos       DDRAM address to set cursor to.
 *
 * @return	LCD1602_OK: Cursor position was successfully set.
 *          LCD1602_INVALID_PARAM: config is NULL or pos > 0x7F.
 *
 * @note	The LCD must already be initialized.
 * 
 * @note    Use LCD1602_LINE_START_0 or LCD1602_LINE_START_1 to set
 *          the cursor to the start of a line.
 ***************************************************************************/
lcd1602_status_t lcd_set_cursor(lcd1602_config_t *config, uint8_t pos)
{
    if ((!config) || (pos > 0x7FU))
        return LCD1602_INVALID_PARAM;
    
    uint8_t cmd = LCD1602_CMD_SET_CURSOR | (pos & 0x7FU);

    return lcd_send_cmd(config, cmd);
}

/**************************************************************************
 * @fn		lcd_clear_display
 *
 * @brief	Clears the LCD's display and returns cursor to home.
 *
 * @param[in] config    Pointer to LCD config struct.
 *
 * @return	LCD1602_OK: Display was successfully cleared.
 *          LCD1602_INVALID_PARAM: config is NULL.
 ***************************************************************************/
lcd1602_status_t lcd_clear_display(lcd1602_config_t *config)
{
    if (!config)
        return LCD1602_INVALID_PARAM;

    return lcd_send_cmd(config, LCD1602_CMD_CLEAR_DISPLAY);
}

/**************************************************************************
 * @fn		lcd_clear_line
 *
 * @brief	Clears one visible LCD line by writing spaces.
 *
 * @param[in] config    Pointer to LCD config struct.
 * @param[in] line      LCD1602_LINE_START_0 or LCD1602_LINE_START_1.
 *
 * @return	LCD1602_OK: Line was successfully cleared.
 *          LCD1602_INVALID_PARAM: config is NULL or line is not 
 *          LCD1602_LINE_START_0 or LCD1602_LINE_START_1.
 *
 * @note	The LCD must be initialized with cursor increment and no 
 *          display shift. The display must not already be shifted.
 * 
 * @note    The cursor is returned to the start of the cleared line.
 ***************************************************************************/
lcd1602_status_t lcd_clear_line(lcd1602_config_t *config, uint8_t line)
{
    if (!config)
        return LCD1602_INVALID_PARAM;
    
    if (line != LCD1602_LINE_START_0 &&
        line != LCD1602_LINE_START_1)
        return LCD1602_INVALID_PARAM;

    lcd_set_cursor(config, line);
    
    for(uint8_t i = 0U; i < LCD1602_LINE_LEN; i++)
        lcd_send_data(config, ' ');

    return lcd_set_cursor(config, line);
}