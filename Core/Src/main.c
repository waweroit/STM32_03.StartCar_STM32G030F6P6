/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include "spi.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RX_MAX 128
#define TX_MAX 128
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
int MyDevID = 4707;
int rootDeviceID = 4705;

LoRa myLoRa;
static volatile Message receivedMessageStruct;
char TxBuffer[TX_MAX];
volatile int       IsReceived = 0;
volatile uint16_t  RxLen      = 0;
volatile uint8_t   RxBuffer[RX_MAX];

int CarEngineStartStop = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

static inline void trim_crlf(char *s, uint16_t *len);
int Transport_Send(const uint8_t *data, int len);
int GetLocalMyDevID(void);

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

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_TIM14_Init();
  /* USER CODE BEGIN 2 */
  DelayInit();
  InitializeMyLoRa(&myLoRa);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  LoRa_startReceiving(&myLoRa);
  while (1)
  {
	  if(IsReceived == 1)// received somethig
	  	{
	  		uint8_t  local_buf[RX_MAX];
	  		uint16_t local_len;

	  		local_len = RxLen;
	  	    for (uint16_t i = 0; i < local_len; ++i)local_buf[i] = RxBuffer[i];
	  		IsReceived = 0;

	  	    local_buf[local_len] = '\0';
	  	    trim_crlf((char*)local_buf, &local_len);

	  		memset((uint8_t*)RxBuffer, 0, sizeof RxBuffer);
	  		//if(UnpackMessage(RxBuffer, &LoraReceivedActionResult) == 1)
	  		if(UnpackMessage((const char*)local_buf, (Message*)&receivedMessageStruct) == true)
	  		{
	  			if(receivedMessageStruct.DeviceID == rootDeviceID && receivedMessageStruct.DestinationDevID == MyDevID)
	  			{
	  				if(receivedMessageStruct.mt == MT_Request)
	  				{
	  					RequestFor RF = receivedMessageStruct.u.request.code;
	  					switch(RF)
	  					{
	  							case ReqRunServoIgnition: {
	  								Message resp = {0};
	  								resp.DeviceID = MyDevID;
	  								resp.DestinationDevID = receivedMessageStruct.DeviceID;
	  								resp.mt    = MT_CarStatus;
	  								resp.u.car.status = 1;

	  								(void)SendMessage(&resp);

	  							} break;

	  							default:
	  								break;

	  					}

	  				}
	  			}
	  		}
		}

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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 8;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{

    if (GPIO_Pin == DIO0_EXTI_Pin)
    {
        int len = LoRa_receive(&myLoRa, (uint8_t*)RxBuffer, RX_MAX-1);
        if (len <= 0) return;

        if (len >= (RX_MAX-1)) len = RX_MAX-1;
        RxBuffer[len] = '\0';
        RxLen = (uint16_t)len;
        IsReceived = 1;
    }
}



static inline void trim_crlf(char *s, uint16_t *len)
{
    while (*len && (s[*len-1] == '\r' || s[*len-1] == '\n' || s[*len-1] == ' ' || s[*len-1] == '\t'))
        s[--(*len)] = '\0';
}

int Transport_Send(const uint8_t *data, int len)
{
	int isSuccess = LoRa_transmit(&myLoRa, (uint8_t *)data, len, TX_MAX);
	memset(TxBuffer, 0, sizeof TxBuffer);
	return isSuccess;
}

int GetLocalMyDevID(void)
{
	return MyDevID;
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
