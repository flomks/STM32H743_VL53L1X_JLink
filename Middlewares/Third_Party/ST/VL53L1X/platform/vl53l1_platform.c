/**
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

#include "i2c.h"
#include "stm32h7xx_hal.h"
#include "vl53l1_platform.h"
#include <string.h>

#define VL53L1_I2C_TIMEOUT_MS 100U

static int8_t VL53L1_HALStatusToError(HAL_StatusTypeDef hal_status)
{
	return (hal_status == HAL_OK) ? 0 : -1;
}

int8_t VL53L1_WriteMulti( uint16_t dev, uint16_t index, uint8_t *pdata, uint32_t count) {
	HAL_StatusTypeDef hal_status;

	hal_status = HAL_I2C_Mem_Write(
	  &hi2c2,
	  dev,
	  index,
	  I2C_MEMADD_SIZE_16BIT,
	  pdata,
	  (uint16_t)count,
	  VL53L1_I2C_TIMEOUT_MS
	);
	
	return VL53L1_HALStatusToError(hal_status);
}

int8_t VL53L1_ReadMulti(uint16_t dev, uint16_t index, uint8_t *pdata, uint32_t count){
	HAL_StatusTypeDef hal_status;

	hal_status = HAL_I2C_Mem_Read(
	  &hi2c2,
	  dev,
	  index,
	  I2C_MEMADD_SIZE_16BIT,
	  pdata,
	  (uint16_t)count,
	  VL53L1_I2C_TIMEOUT_MS
	);
	
	return VL53L1_HALStatusToError(hal_status);
}

int8_t VL53L1_WrByte(uint16_t dev, uint16_t index, uint8_t data) {
	return VL53L1_WriteMulti(dev, index, &data, 1);
}

int8_t VL53L1_WrWord(uint16_t dev, uint16_t index, uint16_t data) {
	uint8_t buffer[2];

	buffer[0] = (uint8_t)(data >> 8);
	buffer[1] = (uint8_t)(data & 0xFF);
	
	return VL53L1_WriteMulti(dev, index, buffer, 2);
}

int8_t VL53L1_WrDWord(uint16_t dev, uint16_t index, uint32_t data) {
	uint8_t buffer[4];

	buffer[0] = (uint8_t)(data >> 24);
	buffer[1] = (uint8_t)((data >> 16) & 0xFF);
	buffer[2] = (uint8_t)((data >> 8) & 0xFF);
	buffer[3] = (uint8_t)(data & 0xFF);
	
	return VL53L1_WriteMulti(dev, index, buffer, 4);
}

int8_t VL53L1_RdByte(uint16_t dev, uint16_t index, uint8_t *data) {
	return VL53L1_ReadMulti(dev, index, data, 1);
}

int8_t VL53L1_RdWord(uint16_t dev, uint16_t index, uint16_t *data) {
	int8_t status;
	uint8_t buffer[2];

	status = VL53L1_ReadMulti(dev, index, buffer, 2);
	if (status == 0) {
		*data = ((uint16_t)buffer[0] << 8) | buffer[1];
	}
	
	return status;
}

int8_t VL53L1_RdDWord(uint16_t dev, uint16_t index, uint32_t *data) {
	int8_t status;
	uint8_t buffer[4];

	status = VL53L1_ReadMulti(dev, index, buffer, 4);
	if (status == 0) {
		*data = ((uint32_t)buffer[0] << 24) |
		        ((uint32_t)buffer[1] << 16) |
		        ((uint32_t)buffer[2] << 8) |
		        buffer[3];
	}
	
	return status;
}

int8_t VL53L1_WaitMs(uint16_t dev, int32_t wait_ms){
	(void)dev;

	if (wait_ms > 0) {
		HAL_Delay((uint32_t)wait_ms);
	}
	
	return 0;
}
