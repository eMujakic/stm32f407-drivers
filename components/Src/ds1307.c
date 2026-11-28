/*
 * ds1307.c
 *
 *  Created on: Nov 23, 2026
 *      Author: ernad
 */

#include "ds1307.h"

// ***************************************************************
// ******************* PRIVATE HELPER FUNCTIONS ******************
// ***************************************************************

// converts a binary byte to BCD
static uint8_t bin_to_bcd(uint8_t bin)
{
    uint8_t tens    = bin / 10U;
    uint8_t units   = bin - (tens*10U);

    return (uint8_t)((tens << 4U) | units);
}

// converts a BCD byte to binary
static uint8_t bcd_to_bin(uint8_t bcd)
{
    uint8_t tens    = (bcd >> 4U);
    uint8_t units   = (bcd & 0xFU);
    
    return (uint8_t) ((tens*10U) + units);
}

/**************************************************************************
 * @fn		ds1307_IsValidTime
 *
 * @brief	validates the pointer and members of an RTC_time_t struct.
 *
 * @param[in] time		Pointer to time struct.
 *
 * @return	0U: The struct pointer or members are invalid.
 *          1U: The struct pointer and members are valid.
 ***************************************************************************/
static uint8_t ds1307_IsValidTime(RTC_time_t *time)
{
    // validate pointer
    if (!time)
    {
        return 0U;
    }

    // validate time
    if (time->seconds > DS1307_MAX_SECONDS  ||
        time->minutes > DS1307_MAX_MINUTES  ||
        time->time_format > DS1307_FORMAT_12_HR)
    {
        return 0U;
    }

    // valiate am/pm
    if ((time->time_format == DS1307_FORMAT_12_HR) && (time->am_pm > DS1307_PM))
    {
        return 0U;
    }

    // validate hours
    if ((time->time_format == DS1307_FORMAT_12_HR && (time->hours > 12U || time->hours < 1U)) ||
        time->hours > 23U)
    {
        return 0U;
    }
    return 1U;
}

/**************************************************************************
 * @fn		ds1307_IsValidDate
 *
 * @brief	validates the pointer and members of an RTC_date_t struct.
 *
 * @param[in] date		Pointer to date struct.
 *
 * @return	0U: The struct pointer or members are invalid.
 *          1U: The struct pointer and members are valid.
 ***************************************************************************/
static uint8_t ds1307_IsValidDate(RTC_date_t *date)
{
    if (!date)
    {
        return 0U;
    }

    // TODO: add leap-year handling

    // validate month
    if ((date->month < 1U) || (date->month > DS1307_MAX_MONTH))
    {
        return 0U;
    }

    static const uint8_t days_in_month[12] =
    {
        31U, 28U, 31U, 30U, 31U, 30U,
        31U, 31U, 30U, 31U, 30U, 31U
    };

    // validate date
    if ((date->date < 1U) || (date->date > days_in_month[date->month - 1U]))
    {
        return 0U;
    }

    // validate year
    if ((date->year < DS1307_YEAR_BASE) || (date->year > (DS1307_YEAR_BASE + DS1307_MAX_YEAR_OFFSET)))
    {
        return 0U;
    }

    // validate day
    if ((date->day < 1U) || (date->day > DS1307_MAX_DAY))
    {
        return 0U;
    }

    return 1U;
}

/**************************************************************************
 * @fn		ds1307_MapI2CStatus
 *
 * @brief	Maps an I2C-driver status to corresponding ds1307 status.
 *
 * @param[in] status    Status returned by i2c api.
 *
 * @return	corresponding ds1307 status.
 ***************************************************************************/
static ds1307_status_t ds1307_MapI2CStatus(status_t status)
{
    if (status == STATUS_OK)
        return DS1307_OK;
    
    if (status == STATUS_NACK)
        return DS1307_ERROR_NACK;
    
    return DS1307_ERROR_I2C;
}

// ***************************************************************
// ********************* API IMPLEMENTATIONS *********************
// ***************************************************************

/**************************************************************************
 * @fn		ds1307_set_time
 *
 * @brief	Sets the seconds, minutes, and hour registers in the DS1307.
 *
 * @details
 * Clears CH to enable oscillation.
 *
 * @param[in] time		    desired time to configure the module to.
 * @param[in] i2c_handle    i2c handle to communicate with.
 *
 * @return	DS1307_OK: Time was set successfully.
 *          DS1307_INVALID_PARAM: An invalid argument was passed.
 *          DS1307_ERROR_I2C: The I2C driver returned an error.
 *          DS1307_ERROR_NACK: The module did not ack its address.
 ***************************************************************************/
ds1307_status_t ds1307_set_time(RTC_time_t *time, I2C_handle_t *i2c_handle)
{
    // validate time struct
    if (ds1307_IsValidTime(time) == 0U)
    {
        return DS1307_INVALID_PARAM;
    }

    // validate i2c pointers
    if (!i2c_handle || !i2c_handle->pI2Cx)
    {
        return DS1307_INVALID_PARAM;
    }

    uint8_t buf[4]; // data buffer to transmit

    // set start-register address value
    buf[0] = DS1307_REG_SEC;

    // set seconds register value
    buf[1] = bin_to_bcd(time->seconds) & (0x7FU); // clear CH to enable oscillator

    // set minute register value
    buf[2] = bin_to_bcd(time->minutes) & (0x7FU);

    // set hour register value
    if (time->time_format == DS1307_FORMAT_12_HR)
    {
        buf[3] = bin_to_bcd(time->hours) & (0x1FU);
        buf[3] |= (1U << DS1307_HRS_FORMAT_BIT); // set to 12-hr format

        if (time->am_pm == DS1307_AM)
            buf[3] &= ~(1U << DS1307_HRS_AM_PM_BIT);    // am
        else
            buf[3] |= (1U << DS1307_HRS_AM_PM_BIT);     // pm
    }
    else // 24-hr format
    {
        buf[3] = bin_to_bcd(time->hours) & (0x3FU);
        buf[3] &= ~(1U << DS1307_HRS_FORMAT_BIT); // set to 24-hr format
    }

    // send buffer via i2c
    status_t status = I2C_MasterSendData(i2c_handle, buf, sizeof(buf), DS1307_I2C_SLAVE_ADDR, I2C_SR_DI);

    return ds1307_MapI2CStatus(status);
}

/**************************************************************************
 * @fn		ds1307_get_time
 *
 * @brief	Reads and decodes the DS1307 time registers.
 *
 * @param[out] time		    Pointer to time struct which will be populated.
 * @param[in] i2c_handle    i2c handle to communicate with.
 *
 * @return	DS1307_OK: Time registers were read and decoded successfully.
 *          DS1307_INVALID_PARAM: A null-pointer was passed.
 *          DS1307_ERROR_I2C: The I2C driver-layer returned an error.
 *          DS1307_ERROR_NACK: The module failed to ACK.
 * 
 * @note    The decoded time values are not validated.
 * 
 * @note    The output structure is not changed if an I2C error occurs.
 ***************************************************************************/
ds1307_status_t ds1307_get_time(RTC_time_t *time, I2C_handle_t *i2c_handle)
{
    // validate pointers
    if (!time || !i2c_handle || !i2c_handle->pI2Cx)
        return DS1307_INVALID_PARAM;

    uint8_t buf[3]; // rx-buffer
    
    // set register pointer with repeated start
    uint8_t reg = DS1307_REG_SEC;
    status_t status = I2C_MasterSendData(i2c_handle, &reg, 1U, DS1307_I2C_SLAVE_ADDR, I2C_SR_EN);

    if(status != STATUS_OK)
        return ds1307_MapI2CStatus(status);

    // receieve time data
    status = I2C_MasterReceiveData(i2c_handle, buf, sizeof(buf), DS1307_I2C_SLAVE_ADDR, I2C_SR_DI);

    if(status != STATUS_OK)
        return ds1307_MapI2CStatus(status);

    // ================ Decode Register Values and Store in Pointer ================

    // get seconds
    time->seconds = bcd_to_bin(buf[0] & 0x7FU);

    // get minutes
    time->minutes = bcd_to_bin(buf[1] & 0x7FU);
    
    // get hrs format
    uint8_t hr_format = (buf[2] >> DS1307_HRS_FORMAT_BIT) & 0x1U;
    
    if (hr_format == DS1307_FORMAT_12_HR)
    {
        time->time_format = DS1307_FORMAT_12_HR;
        time->hours = bcd_to_bin(buf[2] & 0x1FU);
        time->am_pm = (buf[2] >> DS1307_HRS_AM_PM_BIT) & 0x1U;
    }
    else // 24-hr format
    {
        time->time_format = DS1307_FORMAT_24_HR;
        time->hours = bcd_to_bin(buf[2] & 0x3FU);

        // don't-care in 24-hr mode
        time->am_pm = DS1307_AM;
    }
    
    return DS1307_OK;
}

/**************************************************************************
 * @fn		ds1307_set_date
 *
 * @brief	TODO
 *
 * @details
 * TODO
 *
 * @param[in] TODO		TODO
 *
 * @return	DS1307_OK:
 *          DS1307_INVALID_PARAM:
 *
 * @note	TODO
 ***************************************************************************/
ds1307_status_t ds1307_set_date(RTC_date_t *date, I2C_handle_t *i2c_handle)
{
    // validate date struct
    if(ds1307_IsValidDate(date) == 0U)
    {
        return DS1307_INVALID_PARAM;
    }

    // validate i2c pointers
    if (!i2c_handle || !i2c_handle->pI2Cx)
    {
        return DS1307_INVALID_PARAM;
    }

    uint8_t buf[5];

    // set initial register pointer
    buf[0] = DS1307_REG_DAY;

    // set day value
    buf[1] = bin_to_bcd(date->day) & 0x7U;

    // set date value
    buf[2] = bin_to_bcd(date->date) & 0x3FU;

    // set month value
    buf[3] = bin_to_bcd(date->month) & 0x1FU;

    // set year value
    buf[4] = bin_to_bcd(date->year - DS1307_YEAR_BASE);

    // send buffer via i2c
    status_t status = I2C_MasterSendData(i2c_handle, buf, sizeof(buf), DS1307_I2C_SLAVE_ADDR, I2C_SR_DI);

    return ds1307_MapI2CStatus(status);
}

/**************************************************************************
 * @fn		ds1307_get_date
 *
 * @brief	Reads and decodes the DS1307 date registers.
 *
 * @param[out] date		    Pointer to date struct which will be populated.
 * @param[in]  i2c_handle   i2c handle to communicate with.
 *
 * @return	DS1307_OK: Date registers were read and decoded successfully.
 *          DS1307_INVALID_PARAM: A null-pointer was passed.
 *          DS1307_ERROR_I2C: The I2C driver-layer returned an error.
 *          DS1307_ERROR_NACK: The module failed to ACK.
 * 
 * @note    The decoded date values are not validated.
 * 
 * @note    The output structure is not changed if an I2C error occurs.
 * 
 * @note    The decoded year value includes DS1307_YEAR_BASE.
 ***************************************************************************/
ds1307_status_t ds1307_get_date(RTC_date_t *date, I2C_handle_t *i2c_handle)
{
    // validate pointers
    if (!date || !i2c_handle || !i2c_handle->pI2Cx)
        return DS1307_INVALID_PARAM;
    
    uint8_t buf[4]; // rx-buffer

    // set register pointer with repeated start
    uint8_t reg = DS1307_REG_DAY;
    status_t status = I2C_MasterSendData(i2c_handle, &reg, 1U, DS1307_I2C_SLAVE_ADDR, I2C_SR_EN);

    if(status != STATUS_OK)
        return ds1307_MapI2CStatus(status);

    // receive date data
    status = I2C_MasterReceiveData(i2c_handle, buf, sizeof(buf), DS1307_I2C_SLAVE_ADDR, I2C_SR_DI);

    if(status != STATUS_OK)
        return ds1307_MapI2CStatus(status);

    // ================ Decode Register Values and Store in Pointer ================

    // decode and store day
    date->day = bcd_to_bin(buf[0] & 0x7U);

    // decode and store date
    date->date = bcd_to_bin(buf[1] & 0x3FU);

    // decode and store month
    date->month = bcd_to_bin(buf[2] & 0x1FU);

    // decode and store year
    date->year = DS1307_YEAR_BASE + bcd_to_bin(buf[3]);

    return DS1307_OK;
}

/**************************************************************************
 * @fn		rtc_time_to_string
 *
 * @brief	TODO
 *
 * @details
 * TODO
 *
 * @param[in] TODO		TODO
 *
 * @return	None.
 *
 * @note	TODO
 ***************************************************************************/
ds1307_status_t rtc_time_to_string(RTC_time_t *time, char* buf, uint8_t n)
{
    return DS1307_OK;
}

/**************************************************************************
 * @fn		TODO
 *
 * @brief	TODO
 *
 * @details
 * TODO
 *
 * @param[in] TODO		TODO
 *
 * @return	None.
 *
 * @note	TODO
 ***************************************************************************/
ds1307_status_t rtc_date_to_string(RTC_date_t *date, char* buf, uint8_t n)
{
    return DS1307_OK;
}