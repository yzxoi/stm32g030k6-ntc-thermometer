#ifndef APP_CONFIG_H
#define APP_CONFIG_H

/* Application timing. The exercise requires at least two updates per second. */
#define APP_SAMPLE_PERIOD_MS  500U

/*
 * Set to 1 to bypass the ADC and continuously display "1234".
 * This is useful when checking segment and digit wiring. Keep it at 0 for the
 * normal NTC thermometer application.
 */
#define APP_DISPLAY_TEST_MODE 0U

#endif /* APP_CONFIG_H */
