/*
* MotorControl.c
*
*  Created on: May 27, 2025
*      Author: Marco
*/

#include "MotorControl.h"

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;

extern ADC_HandleTypeDef hadc1;
extern ADC_HandleTypeDef hadc2;

extern int8_t zeroLearned;
extern wheelReport reportContainer;
extern FFB_Effect effects[MAX_EFFECTS];
extern bool ffb_active;

#define MAX_VOLTAGE     12.0f
#define CLAMP(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#define ENC_COUNTS_PER_REV (4096 * 4)
#define POLE_PAIRS 15

#define ALIGN_MAGNITUDE 0.2f
#define ALIGN_TIME_MS 500  // time to hold the rotor in place

#define WHEEL_DEGREES 900
#define DEGREES_TO_ENC (22.75f)

// Motor speed and acceleration variables

int16_t speed = 0;
int16_t accel = 0;
int16_t pos = 0;

static int16_t electrical_zero_count = 0;

// VBUS_S value
static float vbus_s = 0.0f;

// Power draw
static float power = 0;
static float maxpower = 0;

// Persistent offsets for ADC baseline calibration
static int32_t Ib_adc0 = 0;
static int32_t Ic_adc0 = 0;

// Phase currents
static int16_t Ib_adc = 0;
static int16_t Ic_adc = 0;
static float Ib = 0, Ic = 0, Ia = 0;
static float I = 0;

int32_t period = 0;
int32_t dutyA = 0;
int32_t dutyB = 0;
int32_t dutyC = 0;


// FOC state
static float id = 0, iq = 0;
static float id_integral = 0, iq_integral = 0;
static float vd = 0, vd0 = 0, vq = 0, vq0=0;
static float valpha = 0, vbeta = 0;
static float va = 0, vb = 0, vc = 0;
static float iq_target = 0, id_target = 0;
static float ph = 0;

int16_t force = 0;

#define ADC_TO_AMP (0.0165f)
#define ADC_TO_V (0.015f)

static float kp = 0.0001f;
static float ki = 0.00001f;

#define A 0.0172f
#define B 0.44f
static float duty = 0;
static float maxduty = 0;

#define CURRENT_PID_CALIBRATION 0

#if CURRENT_PID_CALIBRATION
static int counter = 0;
#endif

void AlignElectricalZero()
{
	float sin_t = 0.0f;
	float cos_t = 1.0f;  // d-axis alignment

	float period = (float)htim1.Init.Period;
	uint32_t ramp_time_ms = ALIGN_TIME_MS;
	uint32_t step_delay_ms = 1;
	uint32_t steps = ramp_time_ms / step_delay_ms;

	for (uint32_t i = 0; i < steps; i++)
	{
		float ramp = (float)i / (float)steps;
		float align_mag = ramp * ALIGN_MAGNITUDE;

		float valpha = align_mag * MAX_VOLTAGE * cos_t;
		float vbeta  = align_mag * MAX_VOLTAGE * sin_t;

		float va = valpha;
		float vb = -0.5f * valpha + sqrtf(3.0f)/2.0f * vbeta;
		float vc = -0.5f * valpha - sqrtf(3.0f)/2.0f * vbeta;

		float dutyA = (0.5f + 0.5f * va / MAX_VOLTAGE) * period;
		float dutyB = (0.5f + 0.5f * vb / MAX_VOLTAGE) * period;
		float dutyC = (0.5f + 0.5f * vc / MAX_VOLTAGE) * period;

		dutyA = CLAMP(dutyA, 0, period);
		dutyB = CLAMP(dutyB, 0, period);
		dutyC = CLAMP(dutyC, 0, period);

		__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, dutyA);
		__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, dutyC);
		__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, dutyB);

		HAL_Delay(step_delay_ms);
	}

	HAL_Delay(3500);

	electrical_zero_count = (int16_t)__HAL_TIM_GET_COUNTER(&htim3);
}


void SetupMotor()
{
	// Start PWM channels
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
	HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);

	HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
	HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2);
	HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3);

	while(!zeroLearned);
	AlignElectricalZero();

	// Set initial PWM to 0
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0);

	HAL_Delay(10);

	// ADC zero offset calibration
	for (int i = 0; i < 256; i++)
	{
		Ib_adc0 += HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_1);

		HAL_Delay(2);

		Ic_adc0 += HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_1);

		HAL_Delay(2);
	}

	Ib_adc0 >>= 8;
	Ic_adc0 >>= 8;

	HAL_TIM_Base_Start_IT(&htim1);

	HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_3);

	int32_t period2 = htim2.Init.Period;

	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, 0*period2); // HIGH
}

void MotorControl(void)
{
	//HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_SET);
	// --- Current sensing ---
	Ib_adc = HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_1);
	Ic_adc = HAL_ADCEx_InjectedGetValue(&hadc2, ADC_INJECTED_RANK_1);

	// --- Voltage sensing ---
	vbus_s = HAL_ADCEx_InjectedGetValue(&hadc1, ADC_INJECTED_RANK_2)*ADC_TO_V; // VBUS sensing

	Ib = (Ib_adc - Ib_adc0)*ADC_TO_AMP;
	Ic = (Ic_adc - Ic_adc0)*ADC_TO_AMP;
	Ia = -(Ib + Ic);

	// --- Electrical angle from encoder ---
	pos = (int16_t)__HAL_TIM_GET_COUNTER(&htim3);
	int16_t offset_enc = pos - electrical_zero_count;
	ph = offset_enc * (2.0f * PI_F * POLE_PAIRS / ENC_COUNTS_PER_REV);

	float sin_t = sinf(ph);
	float cos_t = cosf(ph);

	// --- Clarke Transform ---
	float is_alpha = Ia;
	float is_beta  = (Ia + 2.0f * Ic) / sqrtf(3.0f);

	// --- Park Transform ---
	id = cos_t * is_alpha + sin_t * is_beta;
	iq = -sin_t * is_alpha + cos_t * is_beta;

	#if CURRENT_PID_CALIBRATION

	if(counter==0)HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_SET);

	counter++;

	if(counter==2000)HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_RESET);

	if(counter<2000)
		id_target = 2.0f;
	else
		id_target = 0.0f;
	if(counter==4000)
		counter=0;
	iq_target = 0.0f;

	#else

	// --- Targets (iq_target to be set from force feedback) ---

	float iq_target0 = calculateWheelForce(pos, speed, accel)*ADC_TO_AMP;

	float dx = max(0, abs(pos) - WHEEL_DEGREES*DEGREES_TO_ENC);

	if(dx > 1 && ffb_active) iq_target0 += 5*dx*(pos<0 ? -1 : 1)*ADC_TO_AMP;

	iq_target = CLAMP(iq_target0, -950*ADC_TO_AMP, 950*ADC_TO_AMP);

	#endif

	// --- PI Controllers ---
	vd0 = PI_Controller(id-id_target, &id_integral, kp*(1/ADC_TO_AMP), ki*(1/ADC_TO_AMP), vbus_s*0.1f);
	vq0 = PI_Controller(iq-iq_target, &iq_integral, kp*(1/ADC_TO_AMP), ki*(1/ADC_TO_AMP), vbus_s*0.25f);

	//vd = CLAMP(vd0, -1.5f, 1.5f);
	//vq = CLAMP(vq0, -6.0f, 6.0f);

	// --- Inverse Park Transform ---
	valpha = vd0 * cos_t - vq0 * sin_t;
	vbeta  = vd0 * sin_t + vq0 * cos_t;

	// --- αβ → abc conversion ---
	va = valpha;
	vb = -0.5f * valpha + (sqrtf(3.0f) / 2.0f) * vbeta;
	vc = -0.5f * valpha - (sqrtf(3.0f) / 2.0f) * vbeta;

	// --- Normalize to PWM duty ---
	period = htim1.Init.Period;
	dutyA = (int32_t)(period>>1)+(int32_t)((va / vbus_s) * period);
	dutyB = (int32_t)(period>>1)+(int32_t)((vb / vbus_s) * period);
	dutyC = (int32_t)(period>>1)+(int32_t)((vc / vbus_s) * period);

	// Clamp to valid range
	dutyA = CLAMP(dutyA, 0, period);
	dutyB = CLAMP(dutyB, 0, period);
	dutyC = CLAMP(dutyC, 0, period);

	// --- Basic overcurrent protection ---
	I = sqrtf(Ib * Ib + Ic * Ic + Ia * Ia);

	// --- Apply PWM ---
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, dutyA);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, dutyC);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, dutyB);


	int32_t period2 = htim2.Init.Period;

	// --- Power draw

	power = Ia*va+Ib*vc+Ic*vb;

	if(maxpower<power)maxpower=power;

	if (power > 1.0f)
	{
	    duty = A * powf(power, B);

	    duty = CLAMP(duty,0.0,0.1);

	    __HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, duty * period2);
	}
	else
	{
		maxduty = MAX(maxduty,duty);
		duty = 0;
		__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_3, duty * period2);
	}

	// --- Optional reporting ---
	//reportContainer.Z = I;
	//reportContainer.Dial = id*vd + iq*vq;
	//reportContainer.Slider = vbus_s;

	//HAL_GPIO_WritePin(GPIOC, GPIO_PIN_12, GPIO_PIN_RESET);
}

float PI_Controller(float error, float* integral, float kp, float ki, float limit)
{
	*integral += ki * error;
	*integral = max(-limit, min(limit, *integral));
	float output = kp * error + *integral;
	output = max(-limit, min(limit, output));

	return output;
}
