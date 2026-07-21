#ifndef NTC_THERMOMETER_H
#define NTC_THERMOMETER_H

#include <stdint.h>

typedef enum
{
  NTC_STATUS_OK = 0,
  NTC_STATUS_ADC_ERROR,
  NTC_STATUS_SENSOR_FAULT,
  NTC_STATUS_OUT_OF_RANGE
} NTC_Status;

typedef struct
{
  uint16_t adc_code;
  float resistance_ohm;
  float temperature_c;
} NTC_Measurement;

NTC_Status NTC_Init(void);
NTC_Status NTC_Read(NTC_Measurement *measurement);
NTC_Status NTC_ConvertAdc(uint16_t adc_code, NTC_Measurement *measurement);

#endif /* NTC_THERMOMETER_H */
