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
#include "dma.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdio.h"
#include "string.h"    //使用strlen函数计算字符串长度
#include "stdlib.h"    //用于atoi函数
#include "sys.h"
#include "OLED.h"
#include "delay.h"
#include "bh1750.h"
#include "DHT11.h"
#include "SGP30.h"
#include "LoRa.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
uint16_t light;
uint8_t buff[128];
uint8_t *lora_rx_frame;
uint8_t temperature, humidity;
uint32_t dat;
uint16_t co2Data;

uint8_t manual_pwm_mode = 0; // 手动PWM控制模式
uint8_t manual_pwm_duty = 0; // 手动PWM占空比

#define PWM_DUTY_MAX_PERCENT 90.0f

/* PID相关变量 */
typedef struct {
  float Kp;
  float Ki;
  float Kd;
  int target;        // 目标光强 (x)
  float integral;    // 积分项
  int last_error;    // 上次误差
  float output;      // PWM占空比输出，范围 0~90%
}PID_Controller;

PID_Controller light_pid = {
  .Kp = 0.008f,      // 增大比例系数加快响应
  .Ki = 0.002f,      // 增大积分系数加快响应
  .Kd = 0.004f,      // 增大微分系数
  .target = 1,       // 初始目标光强值
  .integral = 0.0f,
  .last_error = 0,
  .output = 0.0f
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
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

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_TIM2_Init();
  /* USER CODE BEGIN 2 */
  OLED_Init();
  BH1750_Init();
  DHT11_Init();
  SGP30_Init();
  LoRa_Init();
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_2); // PB3 对应 TIM2_CH2

  Delay_ms(100);
  OLED_Clear();
  OLED_ShowString(1, 2, "Light:");
  OLED_ShowString(2, 2, "Temp:");
  OLED_ShowString(3, 2, "Humid:");
  OLED_ShowString(4, 2, "CO2:");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /* 处理LoRa接收，更新目标值 */
    lora_rx_frame = LoRa_GetRxFrame();
    if (lora_rx_frame != NULL)
    {
      if (strncmp((char *)lora_rx_frame, "PWM: ", 5) == 0)
      {
        int duty = atoi((char *)lora_rx_frame + 5);
        if (duty >= 0 && duty <= 100)
        {
          manual_pwm_mode = 1;
          manual_pwm_duty = duty;
        }
      }
      else
      {
        // 假设上位机发送的是纯数字字符串 (例如 "30000")，直接转换为整数
        int new_target = atoi((char *)lora_rx_frame);
        
        // 简单的滤错机制：只有当接收到的数值在合理范围内才更新目标值
        if (new_target > 0 && new_target <= 65535) 
        {
          manual_pwm_mode = 0;
          light_pid.target = new_target;
        }
      }
      if (LoRa_SendString((char *)lora_rx_frame) == ATK_MW1278D_EOK)
      {
        LoRa_RestartRx();
      }
    }

    light = bh_data_read();
    sprintf((char *)buff,"%5d lx",light);
    OLED_ShowString(1, 8, (char *)buff);
    DHT11_Read_Data(&temperature, &humidity);
    sprintf((char *)buff,"%5d ",temperature);
    OLED_ShowString(2, 8, (char *)buff);
    OLED_ShowCC_F16x16(2, 14, 0); // ℃
    sprintf((char *)buff,"%5d %%RH",humidity);
    OLED_ShowString(3, 8, (char *)buff);
    SGP30_ad_write(0x20,0x08);
    dat = SGP30_ad_read();
    co2Data = (dat & 0xffff0000) >> 16;
    sprintf((char *)buff,"%6d ppm",co2Data);
    OLED_ShowString(4, 7, (char *)buff);

    /* 带死区的 PID 算法计算 */
    if (manual_pwm_mode)
    {
      light_pid.output = manual_pwm_duty;
    }
    else
    {
      int error = light_pid.target - light; // 计算偏差
      /* 死区判断：如果偏差在 ±200 之间，不改变 PID 积分和输出，实现迟滞 */
      if (error > 200 || error < -200)
      {
        light_pid.integral += error;
        /* 积分限幅（抗积分饱和），防止系统长时间达不到目标值时积分累加过大 */
        if (light_pid.integral > 200000.0f) light_pid.integral = 200000.0f;
        if (light_pid.integral < -200000.0f) light_pid.integral = -200000.0f;
        /* 位置式 PID 公式 */
        light_pid.output = (light_pid.Kp * error) + 
                           (light_pid.Ki * light_pid.integral) + 
                           (light_pid.Kd * (error - light_pid.last_error));
        light_pid.last_error = error;
      }
      /* 占空比限幅 (0% ~ 90%) 与 PWM 寄存器更新 */
      if (light_pid.output > PWM_DUTY_MAX_PERCENT) light_pid.output = PWM_DUTY_MAX_PERCENT;
      if (light_pid.output < 0.0f)  light_pid.output = 0.0f;
    }

    uint32_t timer_arr = __HAL_TIM_GET_AUTORELOAD(&htim2) + 1;
    const float pwm_duty_percent = light_pid.output;
    uint32_t pwm_ccr = (uint32_t)((pwm_duty_percent / 100.0f) * timer_arr);
    
    // 更新定时器的比较值来改变占空比
    __HAL_TIM_SetCompare(&htim2, TIM_CHANNEL_2, pwm_ccr);

    sprintf((char *)buff,"光照：%5d lx\r\n温度：%5d ℃\r\n湿度：%5d %%RH\r\nCO2：%6d ppm\r\nPWM：%3d%%\r\n\r\n",
          light, temperature, humidity, co2Data, (int)pwm_duty_percent);
    // HAL_UART_Transmit(&huart1, (uint8_t *)buff, strlen((char *)buff), HAL_MAX_DELAY);
    LoRa_SendString((char *)buff);
    // HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    Delay_ms(200);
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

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
