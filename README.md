# STM32G030K6 NTC Digital Thermometer

A four-digit digital thermometer built with an STM32G030K6T6, a 10 kΩ
B3950 NTC thermistor, and a multiplexed common-cathode seven-segment display.
The firmware samples the NTC divider twice per second, converts the ADC result
with the Beta equation, and continuously refreshes the display from a 1 kHz
timer interrupt.

The firmware has been compiled, flashed, and verified on the physical
prototype. This is a functional course prototype rather than a calibrated
precision thermometer.

## Features

- STM32G030K6T6/LQFP32 target
- PA0/ADC channel 0 with startup calibration
- 32-sample averaging every 500 ms
- 10 kΩ, B3950 NTC Beta-model conversion
- Four-digit common-cathode display with one decimal place
- 1 kHz interrupt-driven multiplexing, giving a 250 Hz full-display refresh
- Open-circuit, short-circuit, ADC, and range fault handling
- Built-in `1234` display wiring test
- Debugger-watch values for ADC code, resistance, temperature, and status

## Hardware

### NTC divider

```text
3.3 V ---- 10 kΩ fixed resistor ----+---- PA0 / ADC1_IN0
                                     |
                                  10 kΩ NTC
                                     |
                                    GND
```

The fixed resistor and ADC reference use the same 3.3 V rail, making the
ideal conversion ratiometric.

### Display connections

| MCU pin | Connection | Series component |
|---|---|---|
| PB0 | segment a | 470 Ω |
| PB1 | segment b | 470 Ω |
| PB2 | segment c | 470 Ω |
| PB3 | segment d | 470 Ω |
| PB4 | segment e | 470 Ω |
| PB5 | segment f | 470 Ω |
| PB6 | segment g | 470 Ω |
| PB7 | decimal point | 470 Ω |
| PA2 | digit 1 common cathode driver | 1 kΩ to 9013 base |
| PA3 | digit 2 common cathode driver | 1 kΩ to 9013 base |
| PA4 | digit 3 common cathode driver | 1 kΩ to 9013 base |
| PA5 | digit 4 common cathode driver | 1 kΩ to 9013 base |

For each 9013 NPN transistor, connect the collector to the corresponding
display common cathode and the emitter to GND. The digit drivers are therefore
active high.

> [!IMPORTANT]
> Use the datasheet for the exact display model. Physical display pin numbers
> usually do not follow a, b, c, d, e, f, g order.

The original exercise names PD0–PD3 for digit selection, but those pins are
not exposed by the STM32G030K6T6/LQFP32 used by this prototype. PA2–PA5 provide
the equivalent four GPIO outputs.

## Temperature conversion

For the divider orientation shown above, the NTC resistance is

```text
R_NTC = 10000 × ADC / (4096 - ADC)
```

Temperature is calculated with

```text
1/T = 1/298.15 + ln(R_NTC / 10000) / 3950
T_C = T - 273.15
```

The constants are easy to adjust in
[`Core/Src/ntc_thermometer.c`](Core/Src/ntc_thermometer.c) if a different
thermistor is used.

## Build

Requirements:

- CMake 3.22 or newer
- Ninja
- Arm GNU Toolchain (`arm-none-eabi-gcc`)

Build the Release firmware:

```bash
cmake --preset Release
cmake --build --preset Release
```

The resulting ELF is written to:

```text
build/Release/work-ntc.elf
```

For a debug build, replace `Release` with `Debug`.

## Flash with CMSIS-DAP

Connect SWDIO, SWCLK, GND, and the probe voltage reference. The included
OpenOCD configuration uses CMSIS-DAP at 1 MHz.

Test the connection:

```bash
openocd -f cmsis-debug.cfg -c "init; targets; shutdown"
```

Program and verify the firmware:

```bash
openocd -f cmsis-debug.cfg \
  -c "program build/Release/work-ntc.elf verify reset exit"
```

## Display wiring test

Set `APP_DISPLAY_TEST_MODE` to `1U` in
[`Core/Inc/app_config.h`](Core/Inc/app_config.h), rebuild, and flash. The
display should continuously show:

```text
1234
```

Set the option back to `0U` for normal temperature measurement.

## Runtime behavior

| Display | Meaning |
|---|---|
| `----` | startup |
| `25.0` | example valid temperature |
| `EEEE` | ADC, sensor connection, or supported-range fault |

Useful debugger-watch variables are declared in
[`Core/Inc/thermometer_app.h`](Core/Inc/thermometer_app.h):

- `g_adc_average`
- `g_ntc_resistance_ohm`
- `g_temperature_c`
- `g_sensor_ok`
- `g_sensor_status`

`g_sensor_status` uses the `NTC_Status` values declared in
[`Core/Inc/ntc_thermometer.h`](Core/Inc/ntc_thermometer.h).

## Project structure

```text
Core/
├── Inc/
│   ├── app_config.h          application settings
│   ├── ntc_thermometer.h     measurement API and status types
│   ├── seven_segment.h       display driver API
│   └── thermometer_app.h     application coordinator API
└── Src/
    ├── main.c                CubeMX startup and main loop
    ├── ntc_thermometer.c     ADC averaging and NTC conversion
    ├── seven_segment.c       formatting and multiplexed display driver
    └── thermometer_app.c     500 ms scheduling and fault handling

examples/                     course reference projects
work-ntc.ioc                  STM32CubeMX configuration
cmsis-debug.cfg               OpenOCD CMSIS-DAP configuration
```

CubeMX-generated peripheral initialization remains in `adc.c`, `gpio.c`, and
`tim.c`. Application code is kept in separate modules and added through the
top-level `CMakeLists.txt`.

## Troubleshooting

- **The probe is absent from `lsusb`:** check the USB data cable, USB port,
  probe power, and whether the external CMSIS-DAP probe is connected.
- **OpenOCD sees the probe but not the target:** verify SWDIO, SWCLK, common
  ground, target power, and voltage reference.
- **Digits are recognizable but incorrect:** verify PB0–PB7 against the
  display's segment labels rather than its physical pin order.
- **Digits appear in reverse order:** reverse the `digit_pins` order in
  `Core/Src/seven_segment.c`.
- **The display shows `EEEE`:** verify the divider orientation, PA0 connection,
  common ground, NTC continuity, and fixed-resistor value.

## Related material

- [`ex3b_digital_thermometer_ntc.md`](ex3b_digital_thermometer_ntc.md) — original exercise brief
