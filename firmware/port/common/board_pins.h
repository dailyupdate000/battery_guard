/*
 * board_pins.h -- pin assignment, identical on STM32F103C8 (Blue Pill) and
 * STM32F429 (any package with these pins: LQFP100/144/176, Nucleo-F429ZI).
 * Wiring diagram and reasons: docs/04_hardware_guide.md, section "Pin map".
 *
 *  Pin   Dir  Function                         Notes
 *  PA0   AIN  battery voltage divider          ADC channel 0, 100 nF to GND at the pin
 *  PA1   AIN  charger-side voltage divider     ADC channel 1, 100 nF
 *  PA2   AIN  INA180 output (charge current)   ADC channel 2
 *  PA3   AIN  NTC1 (battery)                   10 k to 3V3, 100 nF
 *  PA4   AIN  NTC2 (battery, optional)         10 k to 3V3, 100 nF
 *  PA5   AIN  water probe                      1 M to 3V3, 100 nF
 *  PA7   IN   vibration switch (to GND)        pull-up, falling edge interrupt
 *  PA8   IN   push button (to GND)             pull-up; short = mute, 3 s = clear
 *  PA9   AF   USART1 TX  -> adapter RX         115200 8N1
 *  PA10  AF   USART1 RX  <- adapter TX
 *  PB6   AF   I2C1 SCL   (BME280, MPU-6050)    4.7 k pull-up to 3V3
 *  PB7   AF   I2C1 SDA                         4.7 k pull-up to 3V3
 *  PB12  OUT  CHG_EN  charger switch           HIGH = charge allowed; 100 k pull-DOWN on board
 *  PB13  OUT  LOAD_EN load switch              HIGH = load on
 *  PB14  OUT  buzzer (NPN)                     HIGH = sound
 *  PB0   OUT  red LED                          HIGH = on
 *  PB1   OUT  green LED                        HIGH = on
 *  PC13  OUT  heartbeat LED                    LOW = on (Blue Pill on-board LED)
 *  DIP switch to GND, internal pull-ups, ON = 1:
 *        bit0 PA6  bit1 PA15  bit2 PB3  bit3 PB4  bit4 PB5
 *        bit5 PB8  bit6 PB9   bit7 PB10 bit8 PB11 bit9 PB15
 *        bits 0-2 chemistry, 3-8 cell count (0 = use console setting), 9 long-life
 *  PA13/PA14 SWD (ST-Link). JTAG is switched off to free PA15, PB3, PB4.
 */
#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#define PIN_CHG_EN    12   /* GPIOB */
#define PIN_LOAD_EN   13   /* GPIOB */
#define PIN_BUZZER    14   /* GPIOB */
#define PIN_LED_RED    0   /* GPIOB */
#define PIN_LED_GREEN  1   /* GPIOB */
#define PIN_LED_HEART 13   /* GPIOC, active low */
#define PIN_BUTTON     8   /* GPIOA */
#define PIN_SHOCK      7   /* GPIOA */

/* DIP bit -> port (0 = A, 1 = B) and pin */
static const unsigned char k_dip_port[10] = { 0, 0, 1, 1, 1, 1, 1, 1, 1, 1 };
static const unsigned char k_dip_pin[10]  = { 6, 15, 3, 4, 5, 8, 9, 10, 11, 15 };

#endif
