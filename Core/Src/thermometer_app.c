#include "thermometer_app.h"

#include "app_config.h"
#include "main.h"
#include "ntc_thermometer.h"
#include "seven_segment.h"
#include "tim.h"

volatile uint16_t g_adc_average = 0U;
volatile float g_ntc_resistance_ohm = 0.0f;
volatile float g_temperature_c = 0.0f;
volatile uint8_t g_sensor_ok = 0U;
volatile uint8_t g_sensor_status = (uint8_t)NTC_STATUS_ADC_ERROR;

static uint32_t last_sample_ms;

void ThermometerApp_Init(void)
{
  SevenSegment_Init();

  if (APP_DISPLAY_TEST_MODE != 0U)
  {
    SevenSegment_ShowTestNumber();
  }
  else if (NTC_Init() != NTC_STATUS_OK)
  {
    Error_Handler();
  }

  if (HAL_TIM_Base_Start_IT(&htim17) != HAL_OK)
  {
    Error_Handler();
  }

  last_sample_ms = HAL_GetTick() - APP_SAMPLE_PERIOD_MS;
}

void ThermometerApp_Run(void)
{
  NTC_Measurement measurement;
  NTC_Status status;
  uint32_t now_ms;

  if (APP_DISPLAY_TEST_MODE != 0U)
  {
    return;
  }

  now_ms = HAL_GetTick();
  if ((uint32_t)(now_ms - last_sample_ms) < APP_SAMPLE_PERIOD_MS)
  {
    return;
  }
  last_sample_ms = now_ms;

  status = NTC_Read(&measurement);
  g_adc_average = measurement.adc_code;
  g_sensor_status = (uint8_t)status;

  if (status != NTC_STATUS_OK)
  {
    g_ntc_resistance_ohm = 0.0f;
    g_temperature_c = 0.0f;
    g_sensor_ok = 0U;
    SevenSegment_ShowFault();
    return;
  }

  g_ntc_resistance_ohm = measurement.resistance_ohm;
  g_temperature_c = measurement.temperature_c;
  g_sensor_ok = 1U;
  SevenSegment_ShowTemperature(measurement.temperature_c);
}

void ThermometerApp_DisplayTick(void)
{
  SevenSegment_ScanTick();
}
