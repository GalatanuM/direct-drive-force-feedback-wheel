/*
 * Encoder.c
 *
 *  Created on: May 27, 2025
 *      Author: Marco
 */

#include <Wheel.h>

#define WHEEL_DEGREES 900

#define DEGREES_TO_ENC (22.75f)

extern TIM_HandleTypeDef htim3;

extern wheelReport reportContainer;

volatile int8_t zeroLearned = 0;
volatile int16_t readValue = 0;
static int16_t enc_max_value = (float)WHEEL_DEGREES*DEGREES_TO_ENC;

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin == ENC_Z_Pin)
	{
		__HAL_TIM_SET_COUNTER(&htim3, 0); // Reset timer counter to 0
		EXTI->IMR &= ~(1 << 9);  // Deactivate interrupt request only on line 9
		zeroLearned = 1;
	}
}

void StartEncoder()
{
	HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
}

void UpdateWheel()
{
	readValue = __HAL_TIM_GET_COUNTER(&htim3);
	if(readValue < -enc_max_value || readValue > enc_max_value) return;
	reportContainer.X = readValue;
}
