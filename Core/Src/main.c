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
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdbool.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#include "as5600.h"
#include "hd44780_lcd.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define USE_I2C_POT
#define POT_I2C_HANDLE_ADDR &hi2c2  // Pot (reference position)
#define POT_SLAVE_ADDR (0x0E << 1)

#define ENC_I2C_HANDLE_ADDR &hi2c2  // AS5600 absolute encoder
#define ENC_RESOLUTION 4096.0f

#define POSITION_SAMPLING_TIME 5 // ms
#define KP_POSITION 0.0002f
#define ARR_MAX 40000000
#define ARR_MIN 200
#define REF_POSITION_RANGE 320.0f // deg
#define NUM_OF_REF_POSITION_STEPS 4
#define STEP_CHANGE_PERIOD 2000 // ms

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// for AS5600 absolute encoder communication debugging
as5600_error_t enc_init_result = 0xFF;
as5600_error_t enc_get_config_result = 0xFF;
as5600_error_t enc_set_config_result = 0xFF;
volatile as5600_error_t enc_get_status_result = 0xFF;

as5600_status_t enc_status;
as5600_configuration_t enc_config;  // read config for debugging
uint16_t enc_angle_raw;

static as5600_configuration_t const m_valid_configuration =
{ .power_mode = AS5600_POWER_MODE_NOM, .hysteresis = AS5600_HYSTERESIS_1LSB,
		.output_stage = AS5600_OUTPUT_STAGE_ANALOG_FR, .pwm_frequency =
				AS5600_PWM_FREQUENCY_920HZ,
		.slow_filter = AS5600_SLOW_FILTER_4X, .ff_threshold =
				AS5600_FF_THRESHOLD_SLOW_FILTER_ONLY, .watchdog = true };

float position_deg;
float ref_position_deg;
float ref_position_presets[NUM_OF_REF_POSITION_STEPS] =
{ REF_POSITION_RANGE / 4, REF_POSITION_RANGE / 3, REF_POSITION_RANGE / 2,
REF_POSITION_RANGE };
float control_signal;

uint8_t enc_error = 0;
uint32_t enc_error_cnt = 0;

uint32_t StepChangeSoftTimer;
uint32_t HeartbeatSoftTimer;
uint8_t heart_toggle = 0;
uint8_t step_cnt = 0;

uint8_t pot_raw_data[4];
uint16_t pot_reading;

HD44780_LCD_t lcd;
char msg[32] = "ufnalski.edu.pl";
uint32_t msglen;
uint8_t lcd_i2c_spread_idx = 0;

// create a glyph for a heart
const uint8_t heart[8] =
{ 0b00000, 0b00000, 0b01010, 0b10101, 0b10001, 0b01010, 0b00100, 0b00000 };

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

uint32_t const my_i2c_xfer(uint8_t const slave_address,
		uint8_t const *const p_tx_buffer, size_t const tx_buffer_size,
		uint8_t *const p_rx_buffer, size_t const rx_buffer_size);

void set_speed(void);
void set_direction(void);
void limit_control_signal(void);
void control_loop(void);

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
	MX_I2C2_Init();
	MX_TIM2_Init();
	MX_TIM17_Init();
	/* USER CODE BEGIN 2 */

	LCD_createI2C(&lcd, &hi2c2);
	LCD_init(&lcd);
	LCD_createCustomChar(&lcd, 0, heart);
	LCD_setCursorPos(&lcd, 0, (16 - strlen(msg)) / 2);
	LCD_sendBuffer(&lcd, (uint8_t*) msg, strlen(msg));

	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);

	TIM17->ARR = POSITION_SAMPLING_TIME * 1000 * /* errata */2;
	// https://www.st.com/resource/en/errata_sheet/es0487-stm32g031x4x6x8-device-errata-stmicroelectronics.pdf
	// 64 MHz vs. 32 MHz
	//	2.6.5 TIM16 and TIM17 are unduly clocked by SYSCLK
	//	Description
	//	The timers TIM16 and TIM17 are unduly clocked by SYSCLK instead of being clocked by the timer clock
	//	TIMPCLK. As a consequence, they do not reflect AHB and APB prescaler settings.
	//	The TIM16 and TIM17 are fully functional as long as the SYSCLK-to-PCLK frequency ratio remains smaller than
	//	or equal to four.
	HAL_TIM_Base_Start_IT(&htim17);  // control loop pacing

	enc_init_result = as5600_init(my_i2c_xfer);
	enc_set_config_result = as5600_set_configuration(&m_valid_configuration);
	enc_get_config_result = as5600_get_configuration(&enc_config);

	StepChangeSoftTimer = HAL_GetTick();
	HeartbeatSoftTimer = HAL_GetTick();
	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1)
	{
		// Sharing the same I2C peripheral with HAL_TIM_PeriodElapsedCallback() would be a very bad design - you can move LCD here and then check enc_error_cnt.
		// Sending data to the LCD is spread throughout several control loop periods.

		if (HAL_GetTick() - HeartbeatSoftTimer > 400)
		{
			HeartbeatSoftTimer = HAL_GetTick();
			heart_toggle ^= 1;
		}

		if (HAL_GetTick() - StepChangeSoftTimer > STEP_CHANGE_PERIOD)
		{
			StepChangeSoftTimer = HAL_GetTick();
			step_cnt++;
			step_cnt %= NUM_OF_REF_POSITION_STEPS;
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
	RCC_OscInitTypeDef RCC_OscInitStruct =
	{ 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct =
	{ 0 };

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
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
	{
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV2;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
	{
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM17)
	{
		control_loop();
	}
}

// https://github.com/raulgotor/ams_as5600
uint32_t const my_i2c_xfer(uint8_t const slave_address,
		uint8_t const *const p_tx_buffer, size_t const tx_buffer_size,
		uint8_t *const p_rx_buffer, size_t const rx_buffer_size)
{

	uint32_t const timeout = 100;
	HAL_StatusTypeDef result = HAL_OK;
	bool is_rx_operation = true;

	if ((NULL == p_tx_buffer) || (0 == tx_buffer_size))
	{
		result = HAL_ERROR;

	}
	else if ((NULL == p_rx_buffer) || (0 == rx_buffer_size))
	{
		is_rx_operation = false;
	}

	if (HAL_OK == result)
	{
		// TX operation
		result = HAL_I2C_Master_Transmit(ENC_I2C_HANDLE_ADDR, slave_address,
				(uint8_t*) p_tx_buffer, (uint16_t) tx_buffer_size, timeout);
	}

	if ((HAL_OK == result) && (is_rx_operation))
	{
		// RX operation
		result = HAL_I2C_Master_Receive(ENC_I2C_HANDLE_ADDR, slave_address,
				p_rx_buffer, rx_buffer_size, timeout);
	}

	return result;
}

void set_speed(void)
{
	TIM2->ARR = control_signal;
	TIM2->CCR1 = control_signal / 2;
	TIM2->CNT = 0;
}

void set_direction(void)
{
	if (control_signal > 0)
	{
		HAL_GPIO_WritePin(DRV8825_DIR_GPIO_Port, DRV8825_DIR_Pin, GPIO_PIN_SET);
	}
	else
	{
		HAL_GPIO_WritePin(DRV8825_DIR_GPIO_Port, DRV8825_DIR_Pin,
				GPIO_PIN_RESET);
	}
}

void limit_control_signal(void)
{
	if (control_signal > ARR_MAX)
	{
		control_signal = ARR_MAX;
	}
	else if (control_signal < ARR_MIN)
	{
		control_signal = ARR_MIN;
	}
	else
	{
		__NOP();
	}
}

void control_loop(void)
{
	if (as5600_get_raw_angle(&enc_angle_raw) == AS5600_ERROR_SUCCESS)
	{
		position_deg = ((float) enc_angle_raw) * 360.0f / ENC_RESOLUTION;

#ifdef USE_I2C_POT
		ref_position_deg = ((float) pot_reading) / 1023.0f * REF_POSITION_RANGE;
#else
		ref_position_deg = ref_position_presets[step_cnt];
#endif

		control_signal = 1.0f
				/ (KP_POSITION * fmod(ref_position_deg - position_deg, 360.0f));

		set_direction();
		control_signal = fabs(control_signal);
		limit_control_signal();
		set_speed();
	}
	else
	{
		enc_error = 1;
		enc_error_cnt++;
	}

	switch (lcd_i2c_spread_idx)
	{
	case 0:
		LCD_setCursorPos(&lcd, 1, 0);
		LCD_sendBuffer(&lcd, (uint8_t*) "                ", 16);
		break;
	case 1:
		msglen = sprintf(msg, "p = %d.%d/%d.%d", (uint16_t) position_deg,
				(uint16_t) ((position_deg - (uint16_t) position_deg) * 10.0f),
				(uint16_t) ref_position_deg,
				(uint16_t) ((ref_position_deg - (uint16_t) ref_position_deg)
						* 10.0f)); // -u_printf_float is not an option :)
		LCD_setCursorPos(&lcd, 1, (16 - msglen) / 2);
		LCD_sendBuffer(&lcd, (uint8_t*) msg, msglen);
		break;
	case 2:
		if (heart_toggle == 1)
		{
			LCD_setCursorPos(&lcd, 1, 15);
			LCD_sendData(&lcd, 0); // heart
		}
		if (enc_error == 1)
		{
			enc_error = 0;
			LCD_setCursorPos(&lcd, 0, 15);
			LCD_sendBuffer(&lcd, (uint8_t*) "?", 1);
		}
		else
		{
			LCD_setCursorPos(&lcd, 0, 15);
			LCD_sendBuffer(&lcd, (uint8_t*) " ", 1);
		}
		break;
	case 3:
#ifdef USE_I2C_POT
		if (HAL_OK == HAL_I2C_Mem_Read(POT_I2C_HANDLE_ADDR, POT_SLAVE_ADDR, 0,
		I2C_MEMADD_SIZE_8BIT, pot_raw_data, 4, 10))
		{
			if ((pot_raw_data[0] == (uint8_t) (~(pot_raw_data[2])))
					&& (pot_raw_data[1] == (uint8_t) (~(pot_raw_data[3]))))
			{
				pot_reading = ((pot_raw_data[0]) << 8) | pot_raw_data[1];
			}
		}
#endif
		break;
	default:
		__NOP();
	}
	lcd_i2c_spread_idx++;
	lcd_i2c_spread_idx %= 4;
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
