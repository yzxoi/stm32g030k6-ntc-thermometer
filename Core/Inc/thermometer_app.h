#ifndef THERMOMETER_APP_H
#define THERMOMETER_APP_H

#include <stdint.h>

/* Debugger-watch values updated after every measurement. */
extern volatile uint16_t g_adc_average;
extern volatile float g_ntc_resistance_ohm;
extern volatile float g_temperature_c;
extern volatile uint8_t g_sensor_ok;
extern volatile uint8_t g_sensor_status;

void ThermometerApp_Init(void);
void ThermometerApp_Run(void);
void ThermometerApp_DisplayTick(void);

#endif /* THERMOMETER_APP_H */
