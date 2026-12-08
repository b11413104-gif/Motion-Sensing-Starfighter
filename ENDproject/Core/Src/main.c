/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define MPU6050_ADDR        0x68U   // AD0 接地之 7-bit 位址
#define MPU_REG_CONFIG      0x1AU   // 數位低通濾波器 (DLPF) 設定暫存器
#define MPU_REG_ACCEL_XOUT  0x3BU   // X/Y/Z 三軸加速度起始位址 (共 6 bytes)
#define MPU_REG_PWR_MGMT_1  0x6BU   // 電源管理暫存器 (寫 0x00 喚醒)
#define MPU_REG_WHO_AM_I    0x75U   // 裝置 ID 暫存器 (預設回傳 0x68)
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
volatile uint8_t  sample_flag = 0;          // TIM6 100Hz 取樣旗標
volatile uint8_t  cal_request = 0;          // 重新歸零校正請求旗標

uint8_t  who_am_i_val   = 0;
uint32_t current_spd    = 100;              // 100 或 400 (kHz)
uint32_t total_tx_cnt   = 0;
uint32_t nack_err_cnt   = 0;
int32_t  shield_th_mg   = 800;              // 跳躍/微蹲護盾觸發門檻 (800 mg = 0.8g 動態突波)

// 腰部穿戴靜止基準值 (Auto-Zero Offset)
int32_t  base_ax = 0, base_ay = 0, base_az = 0;
int32_t  filt_ax = 0, filt_ay = 0, filt_az = 0;

// UART 接收緩衝區
uint8_t  uart_rx_byte;
char     uart_rx_buf[32];
uint8_t  uart_rx_idx = 0;
char     uart_tx_buf[128];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
// 執行 1 秒 (50 筆) 腰部靜止歸零校正，自動扣除重力 1g 分量
void MPU6050_CalibrateZero(void)
{
    uint8_t raw[6];
    int64_t sum_x = 0, sum_y = 0, sum_z = 0;
    uint8_t valid = 0;

    GPIOA->BSRR = GPIO_BSRR_BR5; // 校正期間熄滅外部綠色 LED 提示站直

    for (int i = 0; i < 50; i++) {
        if (I2C1_ReadBurst(MPU6050_ADDR, MPU_REG_ACCEL_XOUT, raw, 6)) {
            sum_x += (int16_t)((raw[0] << 8) | raw[1]);
            sum_y += (int16_t)((raw[2] << 8) | raw[3]);
            sum_z += (int16_t)((raw[4] << 8) | raw[5]);
            valid++;
        }
        HAL_Delay(20);
    }

    if (valid > 0) {
        base_ax = (int32_t)(sum_x / valid);
        base_ay = (int32_t)(sum_y / valid);
        base_az = (int32_t)(sum_z / valid);
        filt_ax = 0; filt_ay = 0; filt_az = 0;
    }

    GPIOA->BSRR = GPIO_BSRR_BS5; // 校正完成，點亮外部綠色 LED
}

// 解析 PC 端下達的熱更新指令 (支援 SPD:400, SPD:100, TH:800, DLPF:3, CAL, REG)
void Parse_UartCommand(char *cmd)
{
    if (strncmp(cmd, "SPD:400", 7) == 0) {
        I2C1_SetSpeed(I2C_TIMING_400K);
        current_spd = 400;
    } else if (strncmp(cmd, "SPD:100", 7) == 0) {
        I2C1_SetSpeed(I2C_TIMING_100K);
        current_spd = 100;
    } else if (strncmp(cmd, "TH:", 3) == 0) {
        shield_th_mg = atoi(cmd + 3);
    } else if (strncmp(cmd, "DLPF:", 5) == 0) {
        uint8_t cfg = (uint8_t)(atoi(cmd + 5) & 0x07);
        I2C1_WriteReg(MPU6050_ADDR, MPU_REG_CONFIG, cfg);
    } else if (strncmp(cmd, "CAL", 3) == 0) {
        cal_request = 1;
    } else if (strncmp(cmd, "REG", 3) == 0) {
        int len = snprintf(uart_tx_buf, sizeof(uart_tx_buf),
            "$REG,WHO=0x%02X,TIMINGR=0x%08lX,CR2=0x%08lX,ISR=0x%08lX\r\n",
            who_am_i_val, I2C1->TIMINGR, I2C1->CR2, I2C1->ISR);
        HAL_UART_Transmit(&huart2, (uint8_t *)uart_tx_buf, len, 20);
    }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_I2C1_Init();
  MX_TIM6_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_Delay(100); // 等待感測器上電穩定

    // 1. 開機讀取 WHO_AM_I (0x75) 驗證通訊，正確值應為 0x68
    I2C1_ReadBurst(MPU6050_ADDR, MPU_REG_WHO_AM_I, &who_am_i_val, 1);

    if (who_am_i_val == 0x68U) {
        // 2. 喚醒 MPU6050 (解除 Sleep 模式) 並設定 DLPF = 3 (44Hz 頻寬濾除抖動)
        I2C1_WriteReg(MPU6050_ADDR, MPU_REG_PWR_MGMT_1, 0x00U);
        I2C1_WriteReg(MPU6050_ADDR, MPU_REG_CONFIG,     0x03U);
        HAL_Delay(50);

        // 3. 執行腰部站直 1 秒自動歸零校正，通過後點亮 PA5 外部綠色 LED
        MPU6050_CalibrateZero();
    } else {
        // 驗證失敗則快閃 PA5 外部綠色 LED 警示接線或位址錯誤
        for (int i = 0; i < 6; i++) {
            GPIOA->ODR ^= GPIO_ODR_OD5;
            HAL_Delay(150);
        }
    }

    // 啟動 TIM6 100Hz 取樣中斷與 USART2 接收中斷
    HAL_TIM_Base_Start_IT(&htim6);
    HAL_UART_Receive_IT(&huart2, &uart_rx_byte, 1);
  /* USER CODE END 2 */

    /* Infinite loop */
      /* USER CODE BEGIN WHILE */
      while (1)
      {
          if (cal_request) {
              cal_request = 0;
              MPU6050_CalibrateZero();
          }

          if (sample_flag) {
              sample_flag = 0;

              // 拉高 PA0 (LATENCY_PIN)，供示波器量測「I2C 讀取 + UART 傳送」總耗時
              GPIOA->BSRR = GPIO_BSRR_BS0;

              uint8_t raw[6] = {0};
              uint8_t ok = I2C1_ReadBurst(MPU6050_ADDR, MPU_REG_ACCEL_XOUT, raw, 6);
              total_tx_cnt++;

              if (ok) {
                  // 合併高低位元組並換算為毫重力單位 mg (MPU6050 ±2g 靈敏度為 16384 LSB/g)
                  int32_t rx = ((int16_t)((raw[0] << 8) | raw[1])) - base_ax;
                  int32_t ry = ((int16_t)((raw[2] << 8) | raw[3])) - base_ay;
                  int32_t rz = ((int16_t)((raw[4] << 8) | raw[5])) - base_az;

                  int32_t mg_x = (rx * 1000) / 16384;
                  int32_t mg_y = (ry * 1000) / 16384;
                  int32_t mg_z = (rz * 1000) / 16384;

                  // 一階低通濾波 (Alpha = 0.25) 抑制身體微晃
                  filt_ax = (filt_ax * 3 + mg_x) / 4;
                  filt_ay = (filt_ay * 3 + mg_y) / 4;
                  filt_az = (filt_az * 3 + mg_z) / 4;

                  // 靜止死區 (Deadzone ±40 mg)，防止站立時戰機自行漂移
                  int32_t out_x = (abs(filt_ax) < 40) ? 0 : filt_ax;
                  int32_t out_y = (abs(filt_ay) < 40) ? 0 : filt_ay;
                  int32_t out_z = (abs(filt_az) < 40) ? 0 : filt_az;

                  // 垂直/動態加速度突波判定能量護盾 (支援任意垂直方向佩戴)
                  int32_t dyn_peak = abs(mg_x) + abs(mg_y) + abs(mg_z);
                  uint8_t shield = (dyn_peak > shield_th_mg) ? 1 : 0;

                  // 輸出三方互證封包：換算物理量(mg) + 護盾旗標 + NACK錯誤統計 + 6 Bytes 原始 Hex Dump
                  int len = snprintf(uart_tx_buf, sizeof(uart_tx_buf),
                      "$STAR,%ld,%ld,%ld,%u,%lu,%lu,%02X %02X %02X %02X %02X %02X\r\n",
                      out_x, out_y, out_z, shield, nack_err_cnt, current_spd,
                      raw[0], raw[1], raw[2], raw[3], raw[4], raw[5]);

                  HAL_UART_Transmit(&huart2, (uint8_t *)uart_tx_buf, len, 10);
              } else {
                  nack_err_cnt++;
              }

              // 拉低 PA0，結束延遲脈寬量測
              GPIOA->BSRR = GPIO_BSRR_BR0;
          } // <-- 補上這個閉合大括號
        /* USER CODE END WHILE */

        /* USER CODE BEGIN 3 */
      }
      /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
    if (htim->Instance == TIM6) {
        sample_flag = 1; // 每 10ms (100Hz) 觸發一次感測器讀取
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        if (uart_rx_byte == '\n' || uart_rx_byte == '\r') {
            if (uart_rx_idx > 0) {
                uart_rx_buf[uart_rx_idx] = '\0';
                Parse_UartCommand(uart_rx_buf);
                uart_rx_idx = 0;
            }
        } else if (uart_rx_idx < sizeof(uart_rx_buf) - 1) {
            uart_rx_buf[uart_rx_idx++] = (char)uart_rx_byte;
        }
        HAL_UART_Receive_IT(&huart2, &uart_rx_byte, 1);
    }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
