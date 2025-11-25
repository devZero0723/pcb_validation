/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define ROW_MAX	21
#define COL_MAX	10
#define THREE_SEC_TICKS 3000*20u
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
static uint16_t _get_sense_pad_val(uint8_t row, uint8_t col);
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart3;
DMA_HandleTypeDef hdma_usart3_tx;

/* USER CODE BEGIN PV */
volatile int timer_flag = 0;

uint16_t sensor_values_buffer[ROW_MAX][COL_MAX]={0};

uint32_t diff_time=0, start_time=0, end_time=0;

uint32_t rv=0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART3_UART_Init(void);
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

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  char *msg = "***********Resuture Velostat Project************\r\n";
  char msg1[60];
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_TIM2_Init();
  MX_USART3_UART_Init();
  /* USER CODE BEGIN 2 */
//  HAL_TIM_Base_Init(&htim2);
//  HAL_TIM_Base_Start_IT(&htim2);

  HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);
  int counter = 0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
//  HAL_UART_Transmit(&huart3, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
#ifdef FAST_SCAN
	  if(timer_flag==1)
	  {
		  if(counter++ != 5)
		  {

			  /* Select a row and column, and adc readings */
			  for(int i=1; i<=ROW_MAX; i++)
			  {
				  for(int j=1; j<=COL_MAX;j++)
				  {
//					  start_time = HAL_GetTick();
					  sensor_values_buffer[i-1][j-1] = _get_sense_pad_val(i, j);
//					  end_time = HAL_GetTick();
//					  diff_time = end_time - start_time;
				  }
			  }

		  }
		  else
		  {
			  //__disable_irq();
			  counter = 0;
			  /* send adc values one row at a time to uart */
			  for(int i=0; i<ROW_MAX; i++)
			  {
				  for(int j=0; j<COL_MAX; j++)
				  {
					  if(j!=(COL_MAX-1))
						  snprintf(msg1, sizeof(msg1), "%d,", sensor_values_buffer[i][j]);
					  else
						  snprintf(msg1, sizeof(msg1), "%d\r\n", sensor_values_buffer[i][j]);
					  HAL_UART_Transmit(&huart3, (uint8_t*)msg1, strlen(msg1), HAL_MAX_DELAY);
				  }
			  }
			  end_time = HAL_GetTick();
			  diff_time = end_time - start_time;
			  char *break_seq = "************************************************\r\n";
			  HAL_UART_Transmit(&huart3, (uint8_t*)break_seq, strlen(break_seq), HAL_MAX_DELAY);
			  //__enable_irq();
			  start_time = HAL_GetTick();
		  }
		  timer_flag = 0;
	  }
  }
#else
  if(HAL_GetTick() <= THREE_SEC_TICKS*100)
  {
  // Set C1 by writing 1 to PA1
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
  // Set C2 by writing 1 to PB0
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_SET);

  HAL_Delay(10);
  /* Start ADC in polling mode */
  HAL_ADC_Start(&hadc1);
  /* start conversion */
  HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
  /* capture return value */
  rv = HAL_ADC_GetValue(&hadc1);

  printf("t: %u, val: %lu\n", uwTick, rv);
  HAL_ADC_Stop(&hadc1);
  // unset C1 by writing 0 to PA1
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_RESET);
  // unset C2 by writing 0 to PB0
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);
  }
#endif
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
  if (HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 1;
  RCC_OscInitStruct.PLL.PLLN = 8;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV7;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV32;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun = ADC_OVR_DATA_PRESERVED;
  hadc1.Init.OversamplingMode = DISABLE;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_5;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_47CYCLES_5;
  sConfig.SingleDiff = ADC_SINGLE_ENDED;
  sConfig.OffsetNumber = ADC_OFFSET_NONE;
  sConfig.Offset = 0;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 999;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 639;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART3_UART_Init(void)
{

  /* USER CODE BEGIN USART3_Init 0 */

  /* USER CODE END USART3_Init 0 */

  /* USER CODE BEGIN USART3_Init 1 */

  /* USER CODE END USART3_Init 1 */
  huart3.Instance = USART3;
  huart3.Init.BaudRate = 115200;
  huart3.Init.WordLength = UART_WORDLENGTH_8B;
  huart3.Init.StopBits = UART_STOPBITS_1;
  huart3.Init.Parity = UART_PARITY_NONE;
  huart3.Init.Mode = UART_MODE_TX_RX;
  huart3.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart3.Init.OverSampling = UART_OVERSAMPLING_16;
  huart3.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart3.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART3_Init 2 */

  /* USER CODE END USART3_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel2_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
/* USER CODE BEGIN MX_GPIO_Init_1 */
/* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, R17_Pin|R18_Pin|R19_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOH, R20_Pin|R21_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, C1_Pin|C2_Pin|C3_Pin|C4_Pin
                          |C5_Pin|C6_Pin|C7_Pin|C8_Pin
                          |C9_Pin|C10_Pin|R8_Pin|R9_Pin
                          |R10_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, R1_Pin|R2_Pin|R3_Pin|R4_Pin
                          |R5_Pin|R6_Pin|R7_Pin|R11_Pin
                          |R12_Pin|R13_Pin|R14_Pin|R15_Pin
                          |R16_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : R17_Pin R18_Pin R19_Pin */
  GPIO_InitStruct.Pin = R17_Pin|R18_Pin|R19_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : R20_Pin R21_Pin */
  GPIO_InitStruct.Pin = R20_Pin|R21_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOH, &GPIO_InitStruct);

  /*Configure GPIO pins : C1_Pin C2_Pin C3_Pin C4_Pin
                           C5_Pin C6_Pin C7_Pin C8_Pin
                           C9_Pin C10_Pin R8_Pin R9_Pin
                           R10_Pin */
  GPIO_InitStruct.Pin = C1_Pin|C2_Pin|C3_Pin|C4_Pin
                          |C5_Pin|C6_Pin|C7_Pin|C8_Pin
                          |C9_Pin|C10_Pin|R8_Pin|R9_Pin
                          |R10_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : R1_Pin R2_Pin R3_Pin R4_Pin
                           R5_Pin R6_Pin R7_Pin R11_Pin
                           R12_Pin R13_Pin R14_Pin R15_Pin
                           R16_Pin */
  GPIO_InitStruct.Pin = R1_Pin|R2_Pin|R3_Pin|R4_Pin
                          |R5_Pin|R6_Pin|R7_Pin|R11_Pin
                          |R12_Pin|R13_Pin|R14_Pin|R15_Pin
                          |R16_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

/* USER CODE BEGIN MX_GPIO_Init_2 */
/* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
int _write(int file, char *ptr, int len) {
    for (int i = 0; i < len; i++) {
        ITM_SendChar((*ptr++));
    }
    return len;
}

#ifdef FAST_SCAN
static uint16_t _get_sense_pad_val(uint8_t row, uint8_t col)
{
	uint16_t rv = 0;
	if(row < 4)
	{
		row -= 1;
		/* select column and row */
		GPIOA->BSRR = (uint32_t)(1u<<col);
		GPIOB->BSRR = (uint32_t)(1u<<row);
		/* Start ADC in polling mode */
		HAL_ADC_Start(&hadc1);
		/* start conversion */
		HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
		/* capture return value */
		rv = HAL_ADC_GetValue(&hadc1);
		/* unselect column and row */
		GPIOA->BRR = (uint32_t)(0x1<<col);
		GPIOB->BRR = (uint32_t)(0x1<<row);
	}
	else if((row >= 4) && (row < 8))
	{
		row += 8;
		/* select column and row */
		GPIOA->BSRR = (uint32_t)(1u<<col);
		GPIOB->BSRR = (uint32_t)(1u<<row);
		/* Start ADC in polling mode */
		HAL_ADC_Start(&hadc1);
		/* start conversion */
		HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
		/* capture return value */
		rv = HAL_ADC_GetValue(&hadc1);
		/* unselect column and row */
		GPIOA->BRR = (uint32_t)(0x1<<col);
		GPIOB->BRR = (uint32_t)(0x1<<row);
	}
	else if((row >= 8) && (row < 10))
	{
		row += 3;
		/* select column and row */
		GPIOA->BSRR = (uint32_t)(1u<<col);
		GPIOA->BSRR = (uint32_t)(1u<<row);
		/* Start ADC in polling mode */
		HAL_ADC_Start(&hadc1);
		/* start conversion */
		HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
		/* capture return value */
		rv = HAL_ADC_GetValue(&hadc1);
		/* unselect column and row */
		GPIOA->BRR = (uint32_t)(0x1<<col);
		GPIOA->BRR = (uint32_t)(0x1<<row);
	}
	else if(row == 10)
	{
		row += 5;
		/* select column and row */
		GPIOA->BSRR = (uint32_t)(1u<<col);
		GPIOA->BSRR = (uint32_t)(1u<<row);
		/* Start ADC in polling mode */
		HAL_ADC_Start(&hadc1);
		/* start conversion */
		HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
		/* capture return value */
		rv = HAL_ADC_GetValue(&hadc1);
		/* unselect column and row */
		GPIOA->BRR = (uint32_t)(0x1<<col);
		GPIOA->BRR = (uint32_t)(0x1<<row);
	}
	else if((row >= 11) && (row < 17))
	{
		row -= 7;
		/* select column and row */
		GPIOA->BSRR = (uint32_t)(1u<<col);
		GPIOB->BSRR = (uint32_t)(1u<<row);
		/* Start ADC in polling mode */
		HAL_ADC_Start(&hadc1);
		/* start conversion */
		HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
		/* capture return value */
		rv = HAL_ADC_GetValue(&hadc1);
		/* unselect column and row */
		GPIOA->BRR = (uint32_t)(0x1<<col);
		GPIOB->BRR = (uint32_t)(0x1<<row);
	}
	else if(row < 20)
	{
		row -= 4;
		/* select column and row */
		GPIOA->BSRR = (uint32_t)(1u<<col);
		GPIOC->BSRR = (uint32_t)(1u<<row);
		/* Start ADC in polling mode */
		HAL_ADC_Start(&hadc1);
		/* start conversion */
		HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
		/* capture return value */
		rv = HAL_ADC_GetValue(&hadc1);
		/* unselect column and row */
		GPIOA->BRR = (uint32_t)(0x1<<col);
		GPIOC->BRR = (uint32_t)(0x1<<row);
	}
	else
	{
		row -= 20;

		/* select column and row */
		GPIOA->BSRR = (uint32_t)(1u<<col);
		GPIOH->BSRR = (uint32_t)(1u<<row);
		/* Start ADC in polling mode */
		HAL_ADC_Start(&hadc1);
		/* start conversion */
		HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY);
		/* capture return value */
		rv = HAL_ADC_GetValue(&hadc1);
		/* unselect column and row */
		GPIOA->BRR = (uint32_t)(0x1<<col);
		GPIOH->BRR = (uint32_t)(0x1<<row);
	}

	return rv;
}
#endif

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* Prevent unused argument(s) compilation warning */
//	htim->Instance->CNT = 0;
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

#ifdef  USE_FULL_ASSERT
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
