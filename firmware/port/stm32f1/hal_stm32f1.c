/*
 * hal_stm32f1.c -- hal.h for the STM32F103C8 ("Blue Pill"), written with
 * ST's STM32F1 HAL (firmware/third_party/stm32f1xx_hal_driver, v1.1.10).
 * The portable core, the drivers and the PC tests only see hal.h; this file
 * maps hal.h onto HAL_* calls. Reference: RM0008 (download from st.com,
 * docs/datasheets/README.md), chapter numbers in the comments.
 *
 * Clock: internal HSI 8 MHz, no PLL, no crystal needed (fewer parts that can
 * fail in cold / vibration; low power). SYSCLK = HCLK = PCLK1 = PCLK2 = 8 MHz,
 * zero flash wait states. SystemInit() and SystemCoreClock come from ST's
 * system_stm32f1xx.c.
 */
#include "stm32f1xx_hal.h"
#include "hal.h"
#include "board_pins.h"

#define PINMASK(p) ((uint16_t)(1u << (p)))

static UART_HandleTypeDef s_uart;
static I2C_HandleTypeDef  s_i2c;
static ADC_HandleTypeDef  s_adc;
static IWDG_HandleTypeDef s_iwdg;

/* -------------------------------------------------------------- time */
void SysTick_Handler(void) { HAL_IncTick(); }                 /* 1 ms, set up by HAL_Init() */
uint32_t hal_millis(void) { return HAL_GetTick(); }
void hal_idle(void) { HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI); }

static void clock_init(void)
{
    /* Make sure the MCU runs from HSI 8 MHz (a debugger or bootloader may
     * have changed the clock), all bus prescalers /1, 0 wait states
     * (<= 24 MHz, RM0008 3.3.3). ADC clock = PCLK2 / 2 = 4 MHz (max 14 MHz). */
    RCC_OscInitTypeDef osc = {0};
    osc.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    osc.HSIState = RCC_HSI_ON;
    osc.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    osc.PLL.PLLState = RCC_PLL_NONE;
    (void)HAL_RCC_OscConfig(&osc);

    RCC_ClkInitTypeDef clk = {0};
    clk.ClockType = RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV1;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    (void)HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_0);

    RCC_PeriphCLKInitTypeDef per = {0};
    per.PeriphClockSelection = RCC_PERIPHCLK_ADC;
    per.AdcClockSelection = RCC_ADCPCLK2_DIV2;
    (void)HAL_RCCEx_PeriphCLKConfig(&per);
}

/* -------------------------------------------------------------- GPIO */
static void gpio_init(GPIO_TypeDef *port, uint16_t pins, uint32_t mode, uint32_t pull)
{
    GPIO_InitTypeDef g = {0};
    g.Pin = pins;
    g.Mode = mode;
    g.Pull = pull;
    g.Speed = GPIO_SPEED_FREQ_LOW;                 /* 2 MHz: less EMI */
    HAL_GPIO_Init(port, &g);
}

static void pin_write(GPIO_TypeDef *g, unsigned pin, bool high)
{
    HAL_GPIO_WritePin(g, PINMASK(pin), high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void hal_out(int which, bool on)
{
    switch (which) {
    case OUT_CHG_EN:    pin_write(GPIOB, PIN_CHG_EN, on); break;
    case OUT_LOAD_EN:   pin_write(GPIOB, PIN_LOAD_EN, on); break;
    case OUT_BUZZER:    pin_write(GPIOB, PIN_BUZZER, on); break;
    case OUT_LED_RED:   pin_write(GPIOB, PIN_LED_RED, on); break;
    case OUT_LED_GREEN: pin_write(GPIOB, PIN_LED_GREEN, on); break;
    case OUT_LED_HEART: pin_write(GPIOC, PIN_LED_HEART, !on); break;   /* active low */
    default: break;
    }
}

bool hal_button(void) { return HAL_GPIO_ReadPin(GPIOA, PINMASK(PIN_BUTTON)) == GPIO_PIN_RESET; }

uint16_t hal_dip_read(void)
{
    uint16_t v = 0;
    for (int i = 0; i < 10; i++) {
        GPIO_TypeDef *g = k_dip_port[i] ? GPIOB : GPIOA;
        if (HAL_GPIO_ReadPin(g, PINMASK(k_dip_pin[i])) == GPIO_PIN_RESET)   /* ON = closed to GND */
            v |= (uint16_t)(1u << i);
    }
    return v;
}

/* -------------------------------------------------- vibration switch */
static volatile uint16_t s_shock;
static volatile uint32_t s_shock_last;
void EXTI9_5_IRQHandler(void) { HAL_GPIO_EXTI_IRQHandler(PINMASK(PIN_SHOCK)); }
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin == PINMASK(PIN_SHOCK)) {
        uint32_t now = HAL_GetTick();
        if (now - s_shock_last >= 5u) { s_shock++; s_shock_last = now; }   /* contact bounce */
    }
}
uint16_t hal_shock_pulses(void)
{
    __disable_irq();
    uint16_t n = s_shock; s_shock = 0;
    __enable_irq();
    return n;
}

/* --------------------------------------------------------------- ADC */
static const uint32_t k_adc_ch[ADC_COUNT] = {                     /* PA0..PA5 */
    ADC_CHANNEL_0, ADC_CHANNEL_1, ADC_CHANNEL_2, ADC_CHANNEL_3, ADC_CHANNEL_4, ADC_CHANNEL_5 };

static uint16_t adc_one(void)
{
    if (HAL_ADC_Start(&s_adc) != HAL_OK) return 0xFFFF;
    if (HAL_ADC_PollForConversion(&s_adc, 2u) != HAL_OK) { (void)HAL_ADC_Stop(&s_adc); return 0xFFFF; }
    return (uint16_t)HAL_ADC_GetValue(&s_adc);
}

void hal_adc_read(uint16_t raw[ADC_COUNT])
{
    for (int i = 0; i < ADC_COUNT; i++) {
        /* Sample time 239.5 cycles: the dividers have 100 nF at the pin, so
         * the source impedance seen by the ADC during sampling is low. */
        ADC_ChannelConfTypeDef ch = {0};
        ch.Channel = k_adc_ch[i];
        ch.Rank = ADC_REGULAR_RANK_1;
        ch.SamplingTime = ADC_SAMPLETIME_239CYCLES_5;
        bool bad = HAL_ADC_ConfigChannel(&s_adc, &ch) != HAL_OK;
        uint32_t sum = 0;
        for (int k = 0; k < 16 && !bad; k++) {
            uint16_t v = adc_one();
            if (v == 0xFFFF) bad = true;
            sum += v;
        }
        /* a stuck ADC reads "open" on every channel: voltages 0 -> F_CONFIG,
         * NTC open -> F_NTC1: charging stops (rule R3) */
        raw[i] = bad ? (i >= ADC_NTC1 ? 4095 : 0) : (uint16_t)(sum / 16u);
    }
}

static void adc_init(void)
{
    s_adc.Instance = ADC1;
    s_adc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    s_adc.Init.ScanConvMode = ADC_SCAN_DISABLE;
    s_adc.Init.ContinuousConvMode = DISABLE;
    s_adc.Init.NbrOfConversion = 1;
    s_adc.Init.DiscontinuousConvMode = DISABLE;
    s_adc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    (void)HAL_ADC_Init(&s_adc);
    (void)HAL_ADCEx_Calibration_Start(&s_adc);           /* self-calibration (RM0008 11.4) */
}

/* -------------------------------------------------------------- UART */
#define RX_SIZE 64u
static volatile uint8_t s_rx[RX_SIZE];
static volatile uint8_t s_rx_head, s_rx_tail;
static uint8_t s_rx_byte;

static void uart_rx_arm(void) { (void)HAL_UART_Receive_IT(&s_uart, &s_rx_byte, 1); }

void USART1_IRQHandler(void) { HAL_UART_IRQHandler(&s_uart); }

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *h)
{
    if (h != &s_uart) return;
    uint8_t next = (uint8_t)((s_rx_head + 1u) % RX_SIZE);
    if (next != s_rx_tail) { s_rx[s_rx_head] = s_rx_byte; s_rx_head = next; }
    uart_rx_arm();
}

/* overrun / noise / framing: the HAL stops reception; start it again */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *h) { if (h == &s_uart) uart_rx_arm(); }

int hal_uart_getc(void)
{
    if (s_uart.RxState == HAL_UART_STATE_READY) uart_rx_arm();  /* never stay deaf */
    if (s_rx_tail == s_rx_head) return -1;
    int ch = s_rx[s_rx_tail];
    s_rx_tail = (uint8_t)((s_rx_tail + 1u) % RX_SIZE);
    return ch;
}

void hal_uart_write(const char *s, size_t len)
{
    /* 32-byte pieces (2.8 ms each at 115200) with a watchdog kick between
     * them, so long outputs never trip the watchdog; a dead UART times out
     * after 10 ms per piece instead of hanging. */
    while (len) {
        uint16_t n = (uint16_t)(len > 32u ? 32u : len);
        if (HAL_UART_Transmit(&s_uart, (const uint8_t *)s, n, 10u) != HAL_OK) return;
        HAL_IWDG_Refresh(&s_iwdg);
        s += n; len -= n;
    }
}

static void uart_init(void)
{
    /* USART1 PA9 TX / PA10 RX, 115200 8N1 (HAL computes BRR from PCLK2 = 8 MHz) */
    s_uart.Instance = USART1;
    s_uart.Init.BaudRate = 115200;
    s_uart.Init.WordLength = UART_WORDLENGTH_8B;
    s_uart.Init.StopBits = UART_STOPBITS_1;
    s_uart.Init.Parity = UART_PARITY_NONE;
    s_uart.Init.Mode = UART_MODE_TX_RX;
    s_uart.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    s_uart.Init.OverSampling = UART_OVERSAMPLING_16;
    (void)HAL_UART_Init(&s_uart);
    HAL_NVIC_SetPriority(USART1_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
    uart_rx_arm();
}

/* --------------------------------------------------------------- I2C */
#define I2C_TIMEOUT_MS 10u

static void i2c_setup(void)
{
    /* Standard mode 100 kHz, 7-bit addresses (RM0008 26.6.8 / 26.6.9) */
    s_i2c.Instance = I2C1;
    s_i2c.Init.ClockSpeed = 100000;
    s_i2c.Init.DutyCycle = I2C_DUTYCYCLE_2;
    s_i2c.Init.OwnAddress1 = 0;
    s_i2c.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    s_i2c.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    s_i2c.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    s_i2c.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
    (void)HAL_I2C_Init(&s_i2c);
}

/* On any error the peripheral is reset and set up again, so a broken
 * sensor cable can never hang the firmware (the protection engine treats a
 * missing sensor as F_SENSOR_ENV). */
static void i2c_fail(void)
{
    (void)HAL_I2C_DeInit(&s_i2c);
    __HAL_RCC_I2C1_FORCE_RESET();
    __HAL_RCC_I2C1_RELEASE_RESET();
    i2c_setup();
}

bool hal_i2c_write(uint8_t addr, const uint8_t *data, size_t len)
{
    if (HAL_I2C_Master_Transmit(&s_i2c, (uint16_t)(addr << 1), (uint8_t *)data, (uint16_t)len,
                                I2C_TIMEOUT_MS) == HAL_OK) return true;
    i2c_fail();
    return false;
}

bool hal_i2c_read_reg(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
    if (!len) return true;
    if (HAL_I2C_Mem_Read(&s_i2c, (uint16_t)(addr << 1), reg, I2C_MEMADD_SIZE_8BIT, data, (uint16_t)len,
                         I2C_TIMEOUT_MS) == HAL_OK) return true;
    i2c_fail();
    return false;
}

/* ------------------------------------------------------------- flash */
/* Last 4 KB of a 64 KB STM32F103C8: bank 0 = pages 60-61, bank 1 = 62-63
 * (1 KB pages, RM0008 3.3.3). The linker script ends the code at 60 KB. */
#define FLASH_STORE_BASE  0x0800F000u
#define FLASH_BANK_SIZE   2048u

uint32_t    hal_flash_bank_size(void) { return FLASH_BANK_SIZE; }
const void *hal_flash_bank_ptr(int bank) { return (const void *)(FLASH_STORE_BASE + (uint32_t)(bank & 1) * FLASH_BANK_SIZE); }

bool hal_flash_erase(int bank)
{
    FLASH_EraseInitTypeDef e = {0};
    uint32_t bad_page = 0;
    e.TypeErase = FLASH_TYPEERASE_PAGES;
    e.PageAddress = (uint32_t)hal_flash_bank_ptr(bank);
    e.NbPages = FLASH_BANK_SIZE / FLASH_PAGE_SIZE;           /* 2 pages, about 40 ms */
    HAL_IWDG_Refresh(&s_iwdg);
    (void)HAL_FLASH_Unlock();
    bool ok = HAL_FLASHEx_Erase(&e, &bad_page) == HAL_OK;
    (void)HAL_FLASH_Lock();
    HAL_IWDG_Refresh(&s_iwdg);
    return ok;
}

bool hal_flash_write(int bank, uint32_t off, const void *data, uint32_t len)
{
    if ((len & 3u) || off + len > FLASH_BANK_SIZE) return false;
    const uint16_t *src = (const uint16_t *)data;
    uint32_t dst = (uint32_t)hal_flash_bank_ptr(bank) + off;
    bool ok = true;
    (void)HAL_FLASH_Unlock();
    for (uint32_t i = 0; i < len / 2u; i++) {                 /* half-word programming (PM0075) */
        uint32_t a = dst + 2u * i;
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, a, src[i]) != HAL_OK) ok = false;
        if (*(volatile const uint16_t *)a != src[i]) ok = false;
    }
    (void)HAL_FLASH_Lock();
    return ok;
}

/* ---------------------------------------------------------- watchdog */
void hal_watchdog_kick(void) { HAL_IWDG_Refresh(&s_iwdg); }

static void iwdg_init(void)
{
    /* LSI 30..60 kHz (DS5319). /64 and reload 1250 -> 1.3 .. 2.7 s, 2 s typical.
     * HAL_IWDG_Init starts the watchdog; it cannot be stopped again. */
    s_iwdg.Instance = IWDG;
    s_iwdg.Init.Prescaler = IWDG_PRESCALER_64;
    s_iwdg.Init.Reload = 1250u;
    (void)HAL_IWDG_Init(&s_iwdg);
}

/* ------------------------------------------------------------- misc */
static uint32_t s_reset_cause;
uint32_t hal_reset_cause(void) { return s_reset_cause; }
const char *hal_board_name(void) { return "STM32F103 (BG-F103)"; }

/* --------------------------------------------------------------- init */
void hal_init(void)
{
    s_reset_cause = (__HAL_RCC_GET_FLAG(RCC_FLAG_IWDGRST) ? 1u : 0u) |
                    (__HAL_RCC_GET_FLAG(RCC_FLAG_PORRST) ? 2u : 0u) |
                    (__HAL_RCC_GET_FLAG(RCC_FLAG_PINRST) ? 4u : 0u);
    __HAL_RCC_CLEAR_RESET_FLAGS();

    (void)HAL_Init();               /* flash prefetch, NVIC grouping, SysTick 1 ms (priority 1) */
    clock_init();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_RCC_ADC1_CLK_ENABLE();
    __HAL_RCC_USART1_CLK_ENABLE();
    __HAL_RCC_I2C1_CLK_ENABLE();

    /* JTAG off, SWD on: frees PA15, PB3, PB4 for the DIP switch (RM0008 9.4.2) */
    __HAL_AFIO_REMAP_SWJ_NOJTAG();

    /* outputs: drive LOW before switching the pin to output (charger OFF) */
    pin_write(GPIOB, PIN_CHG_EN, false);
    pin_write(GPIOB, PIN_LOAD_EN, false);
    pin_write(GPIOB, PIN_BUZZER, false);
    pin_write(GPIOB, PIN_LED_RED, false);
    pin_write(GPIOB, PIN_LED_GREEN, false);
    pin_write(GPIOC, PIN_LED_HEART, true);
    gpio_init(GPIOB, PINMASK(PIN_CHG_EN) | PINMASK(PIN_LOAD_EN) | PINMASK(PIN_BUZZER) |
                     PINMASK(PIN_LED_RED) | PINMASK(PIN_LED_GREEN), GPIO_MODE_OUTPUT_PP, GPIO_NOPULL);
    gpio_init(GPIOC, PINMASK(PIN_LED_HEART), GPIO_MODE_OUTPUT_PP, GPIO_NOPULL);

    gpio_init(GPIOA, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3 | GPIO_PIN_4 | GPIO_PIN_5,
              GPIO_MODE_ANALOG, GPIO_NOPULL);
    gpio_init(GPIOA, PINMASK(PIN_BUTTON), GPIO_MODE_INPUT, GPIO_PULLUP);
    for (int i = 0; i < 10; i++)
        gpio_init(k_dip_port[i] ? GPIOB : GPIOA, PINMASK(k_dip_pin[i]), GPIO_MODE_INPUT, GPIO_PULLUP);

    /* USART1 PA9 TX (alternate push-pull) / PA10 RX (input) */
    gpio_init(GPIOA, GPIO_PIN_9, GPIO_MODE_AF_PP, GPIO_NOPULL);
    gpio_init(GPIOA, GPIO_PIN_10, GPIO_MODE_INPUT, GPIO_NOPULL);
    uart_init();

    /* I2C1 PB6 SCL / PB7 SDA, open drain, external 4.7 k pull-ups */
    gpio_init(GPIOB, GPIO_PIN_6 | GPIO_PIN_7, GPIO_MODE_AF_OD, GPIO_NOPULL);
    i2c_setup();

    /* vibration switch: EXTI7 on PA7, falling edge, pull-up (RM0008 10.2) */
    gpio_init(GPIOA, PINMASK(PIN_SHOCK), GPIO_MODE_IT_FALLING, GPIO_PULLUP);
    HAL_NVIC_SetPriority(EXTI9_5_IRQn, 3, 0);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);

    adc_init();
    iwdg_init();
}
