/*
 * ds1307.h
 *
 *  Created on: Nov 23, 2026
 *      Author: ernad
 */

#ifndef INC_DS1307_H_
#define INC_DS1307_H_

#include "stm32f407xx.h"

// ====================== Century Macro ======================
#define DS1307_YEAR_BASE    2000U

// ====================== Max-Value Macros ======================
#define DS1307_MAX_SECONDS      59U
#define DS1307_MAX_MINUTES      59U
#define DS1307_MAX_DATE         31U
#define DS1307_MAX_MONTH        12U
#define DS1307_MAX_YEAR_OFFSET  99U
#define DS1307_MAX_DAY          7U

// ====================== Bit-Position Macros ======================
#define DS1307_HRS_AM_PM_BIT 5U
#define DS1307_HRS_FORMAT_BIT 6U

// ====================== Status Enum ======================
typedef enum
{
    DS1307_OK               = 0U,
    DS1307_INVALID_PARAM    = 1U,
    DS1307_ERROR_NACK       = 2U,
    DS1307_ERROR_I2C        = 3U,
} ds1307_status_t;

// ====================== I2C Slave-Address Macro ======================
#define DS1307_I2C_SLAVE_ADDR   0x68U

// ====================== Register/RAM Address Macros ======================
#define DS1307_REG_SEC          0x00U
#define DS1307_REG_MIN          0x01U
#define DS1307_REG_HR           0x02U
#define DS1307_REG_DAY          0x03U
#define DS1307_REG_DATE         0x04U
#define DS1307_REG_MONTH        0x05U
#define DS1307_REG_YEAR         0x06U
#define DS1307_REG_CTL          0x07U

#define DS1307_RAM_START        0x08U
#define DS1307_RAM_END          0x3FU

// ====================== Time-Format Macros ======================
#define DS1307_FORMAT_24_HR     0x0U
#define DS1307_FORMAT_12_HR     0x1U

// ====================== AM/PM Macros ======================
#define DS1307_AM 0U
#define DS1307_PM 1U

// ====================== Day Macros ======================
#define MONDAY                  0x1U
#define TUESDAY                 0x2U
#define WEDNESDAY               0x3U
#define THURSDAY                0x4U
#define FRIDAY                  0x5U
#define SATURDAY                0x6U
#define SUNDAY                  0x7U

// ====================== Month Macros ======================
#define JANUARY     1U
#define FEBRUARY    2U
#define MARCH       3U
#define APRIL       4U
#define MAY         5U
#define JUNE        6U
#define JULY        7U
#define AUGUST      8U
#define SEPTEMBER   9U
#define OCTOBER     10U
#define NOVEMBER    11U
#define DECEMBER    12U

// ====================== Date & Time Struct ======================
typedef struct
{
    uint8_t     date;   // day of the month
    uint8_t     month;
    uint16_t    year;
    uint8_t     day;    // day of the week
} RTC_date_t;

typedef struct
{
    uint8_t seconds;
    uint8_t minutes;
    uint8_t hours;
    uint8_t time_format;
    uint8_t am_pm;
} RTC_time_t;

/*********************************************************************************
 * 							APIs supported by this driver
 * 					Check function definitions for more information
 *********************************************************************************/

// Sets the seconds, minutes, and hour registers in the DS1307.
ds1307_status_t ds1307_set_time(RTC_time_t *time, I2C_handle_t *i2c_handle);

// Reads and decodes the DS1307 time registers.
ds1307_status_t ds1307_get_time(RTC_time_t *time, I2C_handle_t *i2c_handle);

// TODO
ds1307_status_t ds1307_set_date(RTC_date_t *date, I2C_handle_t *i2c_handle);

// Reads and decodes the DS1307 date registers.
ds1307_status_t ds1307_get_date(RTC_date_t *date, I2C_handle_t *i2c_handle);

// TODO
ds1307_status_t rtc_time_to_string(RTC_time_t *time, char* buf, uint8_t n);

// TODO
ds1307_status_t rtc_date_to_string(RTC_date_t *date, char* buf, uint8_t n);


#endif /* INC_DS1307_H_ */
