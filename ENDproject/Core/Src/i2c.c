/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    i2c.c
  * @brief   This file provides code for the configuration
  *          of the I2C instances.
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
/* Includes ------------------------------------------------------------------*/
#include "i2c.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

I2C_HandleTypeDef hi2c1;

/* I2C1 init function */
void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x40B285C2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

void HAL_I2C_MspInit(I2C_HandleTypeDef* i2cHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
  if(i2cHandle->Instance==I2C1)
  {
  /* USER CODE BEGIN I2C1_MspInit 0 */

  /* USER CODE END I2C1_MspInit 0 */

  /** Initializes the peripherals clocks
  */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
    PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_PCLK1;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
      Error_Handler();
    }

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**I2C1 GPIO Configuration
    PB8-BOOT0     ------> I2C1_SCL
    PB9     ------> I2C1_SDA
    */
    GPIO_InitStruct.Pin = GPIO_PIN_8|GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF4_I2C1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* I2C1 clock enable */
    __HAL_RCC_I2C1_CLK_ENABLE();
  /* USER CODE BEGIN I2C1_MspInit 1 */

  /* USER CODE END I2C1_MspInit 1 */
  }
}

void HAL_I2C_MspDeInit(I2C_HandleTypeDef* i2cHandle)
{

  if(i2cHandle->Instance==I2C1)
  {
  /* USER CODE BEGIN I2C1_MspDeInit 0 */

  /* USER CODE END I2C1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_I2C1_CLK_DISABLE();

    /**I2C1 GPIO Configuration
    PB8-BOOT0     ------> I2C1_SCL
    PB9     ------> I2C1_SDA
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_8);

    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_9);

  /* USER CODE BEGIN I2C1_MspDeInit 1 */

  /* USER CODE END I2C1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */
// 動態切換 100kHz / 400kHz（必須在 PE=0 時修改 TIMINGR）
void I2C1_SetSpeed(uint32_t timing_val)
{
    I2C1->CR1 &= ~I2C_CR1_PE;           // 關閉 I2C1 周邊
    while (I2C1->CR1 & I2C_CR1_PE);     // 等待硬體確認關閉
    I2C1->TIMINGR = timing_val;         // 寫入新時序參數
    I2C1->CR1 |= I2C_CR1_PE;            // 重新致能 I2C1
}

// 匯流排卡死自救：暫時將 PB8(SCL) 切為 GPIO 打出 9 個 Clock 釋放從機 SDA
void I2C1_BusRecovery(void)
{
    I2C1->CR1 &= ~I2C_CR1_PE;

    // 將 PB8 (MODER[17:16]) 設為一般輸出模式 (01)
    GPIOB->MODER &= ~(3U << (8 * 2));
    GPIOB->MODER |=  (1U << (8 * 2));

    for (int i = 0; i < 9; i++) {
        GPIOB->BSRR = GPIO_BSRR_BR8;    // SCL 拉低
        for (volatile int d = 0; d < 200; d++);
        GPIOB->BSRR = GPIO_BSRR_BS8;    // SCL 放開（靠 2kΩ 上拉回高）
        for (volatile int d = 0; d < 200; d++);
    }

    // 恢復 PB8 為 AF4 複用功能 (10)
    GPIOB->MODER &= ~(3U << (8 * 2));
    GPIOB->MODER |=  (2U << (8 * 2));

    I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF | I2C_ICR_BERRCF;
    I2C1->CR1 |= I2C_CR1_PE;
}

// 單一暫存器寫入（用於喚醒 MPU6050 與修改 DLPF 濾波器）
uint8_t I2C1_WriteReg(uint8_t dev_addr_7bit, uint8_t reg_addr, uint8_t data)
{
    uint32_t timeout = I2C_TIMEOUT_MAX;

    // 清除殘留旗標
    I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF;

    // 填表：7-bit 位址左移進 SADD[7:1]、寫入 2 bytes (暫存器+數值)、自動 STOP
    I2C1->CR2 = ((uint32_t)dev_addr_7bit << 1)
              | (2U << I2C_CR2_NBYTES_Pos)
              | I2C_CR2_AUTOEND
              | I2C_CR2_START;

    // 送出暫存器位址
    while (!(I2C1->ISR & I2C_ISR_TXIS)) {
        if (I2C1->ISR & I2C_ISR_NACKF) {
            I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF;
            return 0;
        }
        if (--timeout == 0) { I2C1_BusRecovery(); return 0; }
    }
    I2C1->TXDR = reg_addr;

    // 送出寫入數值
    timeout = I2C_TIMEOUT_MAX;
    while (!(I2C1->ISR & I2C_ISR_TXIS)) {
        if (--timeout == 0) { I2C1_BusRecovery(); return 0; }
    }
    I2C1->TXDR = data;

    // 等待硬體自動送出 STOP
    timeout = I2C_TIMEOUT_MAX;
    while (!(I2C1->ISR & I2C_ISR_STOPF)) {
        if (--timeout == 0) { I2C1_BusRecovery(); return 0; }
    }
    I2C1->ICR = I2C_ICR_STOPCF;
    return 1;
}

// 原子連續讀取：先寫入暫存器指標 -> Repeated START (Sr) -> 連續讀 len bytes
uint8_t I2C1_ReadBurst(uint8_t dev_addr_7bit, uint8_t start_reg, uint8_t *buf, uint8_t len)
{
    uint32_t timeout = I2C_TIMEOUT_MAX;
    I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF;

    // 第一段：寫入 1 byte 暫存器指標（不設 AUTOEND，保留匯流排控制權以發 Sr）
    I2C1->CR2 = ((uint32_t)dev_addr_7bit << 1)
              | (1U << I2C_CR2_NBYTES_Pos)
              | I2C_CR2_START;

    while (!(I2C1->ISR & I2C_ISR_TXIS)) {
        if (I2C1->ISR & I2C_ISR_NACKF) {
            I2C1->ICR = I2C_ICR_NACKCF | I2C_ICR_STOPCF;
            return 0;
        }
        if (--timeout == 0) { I2C1_BusRecovery(); return 0; }
    }
    I2C1->TXDR = start_reg;

    // 等待第一段傳送完成 (TC = 1)
    timeout = I2C_TIMEOUT_MAX;
    while (!(I2C1->ISR & I2C_ISR_TC)) {
        if (--timeout == 0) { I2C1_BusRecovery(); return 0; }
    }

    // 第二段：原地發出 Repeated START 並切換為讀取模式 (RD_WRN = 1)，收滿自動 STOP
    I2C1->CR2 = ((uint32_t)dev_addr_7bit << 1)
              | ((uint32_t)len << I2C_CR2_NBYTES_Pos)
              | I2C_CR2_RD_WRN
              | I2C_CR2_AUTOEND
              | I2C_CR2_START;

    for (uint8_t i = 0; i < len; i++) {
        timeout = I2C_TIMEOUT_MAX;
        while (!(I2C1->ISR & I2C_ISR_RXNE)) {
            if (--timeout == 0) { I2C1_BusRecovery(); return 0; }
        }
        buf[i] = (uint8_t)(I2C1->RXDR);
    }

    timeout = I2C_TIMEOUT_MAX;
    while (!(I2C1->ISR & I2C_ISR_STOPF)) {
        if (--timeout == 0) { I2C1_BusRecovery(); return 0; }
    }
    I2C1->ICR = I2C_ICR_STOPCF;
    return 1;
}
/* USER CODE END 1 */

