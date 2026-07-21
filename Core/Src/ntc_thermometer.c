#include "ntc_thermometer.h"

#include "adc.h"

#include <math.h>
#include <stddef.h>

#define ADC_SAMPLE_COUNT       32U
#define ADC_FULL_SCALE         4096.0f
#define ADC_FAULT_LOW_CODE     2U
#define ADC_FAULT_HIGH_CODE    4093U
#define ADC_POLL_TIMEOUT_MS    10U

#define SERIES_RESISTOR_OHM    10000.0f
#define NTC_R25_OHM            10000.0f
#define NTC_BETA_K             3950.0f
#define NTC_T25_K              298.15f
#define KELVIN_OFFSET          273.15f
#define MIN_VALID_TEMP_C       (-40.0f)
#define MAX_VALID_TEMP_C       125.0f

static NTC_Status ReadAverage(uint16_t *average)
{
  uint32_t sum = 0U;

  if (average == NULL)
  {
    return NTC_STATUS_ADC_ERROR;
  }

  for (uint32_t i = 0U; i < ADC_SAMPLE_COUNT; ++i)
  {
    if (HAL_ADC_Start(&hadc1) != HAL_OK)
    {
      (void)HAL_ADC_Stop(&hadc1);
      return NTC_STATUS_ADC_ERROR;
    }

    if (HAL_ADC_PollForConversion(&hadc1, ADC_POLL_TIMEOUT_MS) != HAL_OK)
    {
      (void)HAL_ADC_Stop(&hadc1);
      return NTC_STATUS_ADC_ERROR;
    }

    sum += HAL_ADC_GetValue(&hadc1);
  }

  *average = (uint16_t)((sum + (ADC_SAMPLE_COUNT / 2U)) /
                       ADC_SAMPLE_COUNT);
  return NTC_STATUS_OK;
}

NTC_Status NTC_Init(void)
{
  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
  {
    return NTC_STATUS_ADC_ERROR;
  }
  return NTC_STATUS_OK;
}

NTC_Status NTC_ConvertAdc(uint16_t adc_code, NTC_Measurement *measurement)
{
  float resistance;
  float inverse_temperature;
  float temperature;

  if (measurement == NULL)
  {
    return NTC_STATUS_ADC_ERROR;
  }

  measurement->adc_code = adc_code;
  measurement->resistance_ohm = 0.0f;
  measurement->temperature_c = 0.0f;

  if ((adc_code <= ADC_FAULT_LOW_CODE) ||
      (adc_code >= ADC_FAULT_HIGH_CODE))
  {
    return NTC_STATUS_SENSOR_FAULT;
  }

  /* Divider: 3.3 V -> 10 kOhm -> PA0 -> NTC -> GND. */
  resistance = SERIES_RESISTOR_OHM * (float)adc_code /
               (ADC_FULL_SCALE - (float)adc_code);
  inverse_temperature = (1.0f / NTC_T25_K) +
                        (logf(resistance / NTC_R25_OHM) / NTC_BETA_K);
  temperature = (1.0f / inverse_temperature) - KELVIN_OFFSET;

  if (!isfinite(resistance) || !isfinite(temperature) ||
      (temperature < MIN_VALID_TEMP_C) ||
      (temperature > MAX_VALID_TEMP_C))
  {
    return NTC_STATUS_OUT_OF_RANGE;
  }

  measurement->resistance_ohm = resistance;
  measurement->temperature_c = temperature;
  return NTC_STATUS_OK;
}

NTC_Status NTC_Read(NTC_Measurement *measurement)
{
  uint16_t adc_code;
  NTC_Status status;

  if (measurement == NULL)
  {
    return NTC_STATUS_ADC_ERROR;
  }

  measurement->adc_code = 0U;
  measurement->resistance_ohm = 0.0f;
  measurement->temperature_c = 0.0f;

  status = ReadAverage(&adc_code);
  if (status != NTC_STATUS_OK)
  {
    return status;
  }

  return NTC_ConvertAdc(adc_code, measurement);
}
