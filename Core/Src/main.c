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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include "VL53L1X_api.h"
#include "SEGGER_RTT.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define TOF_I2C_ADDRESS_7BIT  0x29u
#define TOF_I2C_ADDRESS       (TOF_I2C_ADDRESS_7BIT << 1)

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

static HAL_StatusTypeDef tof_status = HAL_ERROR;
static uint32_t last_heartbeat_time = 0;
static int8_t tof_api_status = -1;
static int8_t tof_ready_status = -1;
static int8_t tof_distance_status = -1;
static uint8_t tof_data_ready = 0;
static uint16_t tof_distance_mm = 0;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MPU_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MPU Configuration--------------------------------------------------------*/
  MPU_Config();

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
  MX_I2C2_Init();
  /* USER CODE BEGIN 2 */

  SEGGER_RTT_Init();
  SEGGER_RTT_WriteString(0, "\r\n========================================\r\n");
  SEGGER_RTT_WriteString(0, " STM32H743 TOF I2C Test\r\n");
  SEGGER_RTT_WriteString(0, " Debug: SEGGER J-Link RTT\r\n");
  SEGGER_RTT_WriteString(0, "========================================\r\n");

  SEGGER_RTT_WriteString(0, "Resetting TOF sensor...\r\n");
  HAL_GPIO_WritePin(TOF_SHUT_GPIO_Port, TOF_SHUT_Pin, GPIO_PIN_RESET);
  HAL_Delay(10);

  HAL_GPIO_WritePin(TOF_SHUT_GPIO_Port, TOF_SHUT_Pin, GPIO_PIN_SET);
  HAL_Delay(100);

  SEGGER_RTT_printf(
      0,
      "Checking VL53L1X at I2C address 0x%02X...\r\n",
      (unsigned)TOF_I2C_ADDRESS_7BIT
  );

  tof_status = HAL_I2C_IsDeviceReady(&hi2c2, TOF_I2C_ADDRESS, 3, 100);

  if (tof_status == HAL_OK)
  {
    SEGGER_RTT_WriteString(0, "VL53L1X detected: HAL_OK\r\n");

    tof_api_status = VL53L1X_SensorInit(TOF_I2C_ADDRESS);
    SEGGER_RTT_printf(0, "SensorInit status=%d\r\n", tof_api_status);

    if (tof_api_status == 0)
    {
      tof_api_status = VL53L1X_StartRanging(TOF_I2C_ADDRESS);
      SEGGER_RTT_printf(0, "StartRanging status=%d\r\n", tof_api_status);
    }
  }
  else
  {
    tof_api_status = -1;
    SEGGER_RTT_printf(
        0,
        "VL53L1X not responding: HAL status=%u, I2C error=0x%08X\r\n",
        (unsigned)tof_status,
        (unsigned)HAL_I2C_GetError(&hi2c2)
    );
  }

  last_heartbeat_time = HAL_GetTick();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    uint32_t now = HAL_GetTick();

    if ((now - last_heartbeat_time) >= 1000u)
    {
      last_heartbeat_time = now;
      SEGGER_RTT_printf(
          0,
          "alive: %u s, hal=%u, api=%d, ready_status=%d, ready=%u, dist_status=%d, distance=%u mm\r\n",
          (unsigned)(now / 1000u),
          (unsigned)tof_status,
          tof_api_status,
          tof_ready_status,
          (unsigned)tof_data_ready,
          tof_distance_status,
          (unsigned)tof_distance_mm
      );
    }

    if (tof_api_status == 0)
    {
      tof_data_ready = 0;

      tof_ready_status = VL53L1X_CheckForDataReady(TOF_I2C_ADDRESS, &tof_data_ready);
      if (tof_ready_status == 0)
      {
        if (tof_data_ready)
        {
          tof_distance_status = VL53L1X_GetDistance(TOF_I2C_ADDRESS, &tof_distance_mm);
          if (tof_distance_status == 0)
          {
            SEGGER_RTT_printf(0, "Distance: %u mm\r\n", tof_distance_mm);
          }

          VL53L1X_ClearInterrupt(TOF_I2C_ADDRESS);
        }
      }
    }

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

  /** Supply configuration update enable
  */
  HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

  /** Configure the main internal regulator output voltage
  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_D3PCLK1|RCC_CLOCKTYPE_D1PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.SYSCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV1;
  RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

 /* MPU Configuration */

void MPU_Config(void)
{
  MPU_Region_InitTypeDef MPU_InitStruct = {0};

  /* Disables the MPU */
  HAL_MPU_Disable();

  /** Initializes and configures the Region and the memory to be protected
  */
  MPU_InitStruct.Enable = MPU_REGION_ENABLE;
  MPU_InitStruct.Number = MPU_REGION_NUMBER0;
  MPU_InitStruct.BaseAddress = 0x0;
  MPU_InitStruct.Size = MPU_REGION_SIZE_4GB;
  MPU_InitStruct.SubRegionDisable = 0x87;
  MPU_InitStruct.TypeExtField = MPU_TEX_LEVEL0;
  MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
  MPU_InitStruct.DisableExec = MPU_INSTRUCTION_ACCESS_DISABLE;
  MPU_InitStruct.IsShareable = MPU_ACCESS_SHAREABLE;
  MPU_InitStruct.IsCacheable = MPU_ACCESS_NOT_CACHEABLE;
  MPU_InitStruct.IsBufferable = MPU_ACCESS_NOT_BUFFERABLE;

  HAL_MPU_ConfigRegion(&MPU_InitStruct);
  /* Enables the MPU */
  HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);

}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  SEGGER_RTT_WriteString(0, "\r\n[FATAL] Error_Handler() called\r\n");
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
