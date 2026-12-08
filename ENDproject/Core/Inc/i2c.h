/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    i2c.h
  * @brief   This file contains all the function prototypes for
  *          the i2c.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __I2C_H__
#define __I2C_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern I2C_HandleTypeDef hi2c1;

/* USER CODE BEGIN Private defines */
#define I2C_TIMING_100K   0x40B285C2   // Standard Mode (100 kHz)
#define I2C_TIMING_400K   0x40621236   // Fast Mode (400 kHz)
#define I2C_TIMEOUT_MAX     50000U        // 旗標等待超時上限，防止匯流排死當
/* USER CODE END Private defines */

void MX_I2C1_Init(void);

/* USER CODE BEGIN Prototypes */
void     I2C1_SetSpeed(uint32_t timing_val);
void     I2C1_BusRecovery(void);
uint8_t  I2C1_WriteReg(uint8_t dev_addr_7bit, uint8_t reg_addr, uint8_t data);
uint8_t  I2C1_ReadBurst(uint8_t dev_addr_7bit, uint8_t start_reg, uint8_t *buf, uint8_t len);
/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __I2C_H__ */

