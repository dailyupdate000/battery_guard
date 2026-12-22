/*
 * hal_stm32f1.c -- hal.h for the STM32F103C8 ("Blue Pill"), register level,
 * no ST HAL / CubeMX needed. Reference: RM0008 (docs/datasheets/), chapter
 * numbers in the comments.
 *
 * Clock: internal HSI 8 MHz, no PLL, no crystal needed (fewer parts that can
 * fail in cold / vibration; low power). SYSCLK = HCLK = PCLK1 = PCLK2 = 8 MHz,
 * zero flash wait states.
 */
#include "stm32f1xx.h"
#include "hal.h"
#include "board_pins.h"

/* -------------------------------------------------------------- time */
static volatile uint32_t s_ms;
void SysTick_Handler(void) { s_ms++; }
uint32_t hal_millis(void) { return s_ms; }
void hal_idle(void) { __WFI(); }

uint32_t SystemCoreClock = 8000000u;   /* CMSIS variable, HSI 8 MHz */

void SystemInit(void)
{
    /* Reset state already runs on HSI 8 MHz; make sure of it (a debugger
     * or bootloader may have changed the clock). */
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY)) {}
    RCC->CFGR = 0;                      /* SW = HSI, all prescalers /1, ADCPRE /2 */
    FLASH->ACR = FLASH_ACR_PRFTBE;      /* 0 wait states (<= 24 MHz, RM0008 3.3.3) */
}

/* -------------------------------------------------------------- GPIO */
/* 4-bit CNF/MODE field (RM0008 9.2.1/9.2.2) */
#define G_ANALOG   0x0u
#define G_IN_FLOAT 0x4u
#define G_IN_PULL  0x8u     /* pull-up or -down, chosen by ODR */
#define G_OUT_PP   0x2u     /* push-pull, 2 MHz                */
#define G_AF_PP    0xAu
#define G_AF_OD    0xEu

static void gpio_cfg(GPIO_TypeDef *g, unsigned pin, uint32_t mode)
{
    volatile uint32_t *r = pin < 8 ? &g->CRL : &g->CRH;
    unsigned sh = (pin & 7u) * 4u;
    *r = (*r & ~(0xFu << sh)) | (mode << sh);
}

static void pin_write(GPIO_TypeDef *g, unsigned pin, bool high)
{
    g->BSRR = high ? (1u << pin) : (1u << (pin + 16u));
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

bool hal_button(void) { return (GPIOA->IDR & (1u << PIN_BUTTON)) == 0; }

uint16_t hal_dip_read(void)
{
    uint16_t v = 0;
    for (int i = 0; i < 10; i++) {
        GPIO_TypeDef *g = k_dip_port[i] ? GPIOB : GPIOA;
        if (!(g->IDR & (1u << k_dip_pin[i]))) v |= (uint16_t)(1u << i);   /* ON = closed to GND */
    }
    return v;
}

/* -------------------------------------------------- vibration switch */
static volatile uint16_t s_shock;
static volatile uint32_t s_shock_last;
void EXTI9_5_IRQHandler(void)
{
    if (EXTI->PR & (1u << PIN_SHOCK)) {
        EXTI->PR = 1u << PIN_SHOCK;                       /* write 1 to clear */
        if (s_ms - s_shock_last >= 5u) { s_shock++; s_shock_last = s_ms; }   /* contact bounce */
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
static const uint8_t k_adc_ch[ADC_COUNT] = { 0, 1, 2, 3, 4, 5 };   /* PA0..PA5 */

static uint16_t adc_one(uint8_t ch)
{
    ADC1->SQR3 = ch;
    ADC1->CR2 |= ADC_CR2_SWSTART;
    uint32_t n = 100000u;
    while (!(ADC1->SR & ADC_SR_EOC)) if (!--n) return 0xFFFF;
    return (uint16_t)ADC1->DR;
}

void hal_adc_read(uint16_t raw[ADC_COUNT])
{
    for (int i = 0; i < ADC_COUNT; i++) {
        uint32_t sum = 0;
        bool bad = false;
        for (int k = 0; k < 16; k++) {
            uint16_t v = adc_one(k_adc_ch[i]);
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
    /* ADC clock = PCLK2 / 2 = 4 MHz (max 14 MHz). Sample time 239.5 cycles
     * on every channel (SMPx = 111): the dividers have 100 nF at the pin, so
     * the source impedance seen by the ADC during sampling is low. */
    ADC1->SMPR2 = 0x3FFFFFFFu;
    ADC1->SMPR1 = 0x00FFFFFFu;
    ADC1->CR2 = ADC_CR2_EXTTRIG | ADC_CR2_EXTSEL;    /* EXTSEL 111 = SWSTART */
    ADC1->CR2 |= ADC_CR2_ADON;                       /* power up             */
    for (volatile int i = 0; i < 1000; i++) {}       /* tSTAB ~1 us          */
    ADC1->CR2 |= ADC_CR2_RSTCAL;
    while (ADC1->CR2 & ADC_CR2_RSTCAL) {}
    ADC1->CR2 |= ADC_CR2_CAL;                        /* self-calibration     */
    while (ADC1->CR2 & ADC_CR2_CAL) {}
}

/* -------------------------------------------------------------- UART */
#define RX_SIZE 64u
static volatile uint8_t s_rx[RX_SIZE];
static volatile uint8_t s_rx_head, s_rx_tail;

void USART1_IRQHandler(void)
{
    uint32_t sr = USART1->SR;
    if (sr & (USART_SR_RXNE | USART_SR_ORE)) {
        uint8_t ch = (uint8_t)USART1->DR;          /* reading DR also clears ORE */
        uint8_t next = (uint8_t)((s_rx_head + 1u) % RX_SIZE);
        if (next != s_rx_tail) { s_rx[s_rx_head] = ch; s_rx_head = next; }
    }
}

int hal_uart_getc(void)
{
    if (s_rx_tail == s_rx_head) return -1;
    int ch = s_rx[s_rx_tail];
    s_rx_tail = (uint8_t)((s_rx_tail + 1u) % RX_SIZE);
    return ch;
}

void hal_uart_write(const char *s, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        uint32_t n = 20000u;                         /* never hang on a dead UART */
        while (!(USART1->SR & USART_SR_TXE)) { if (!--n) return; }
        USART1->DR = (uint8_t)s[i];
        IWDG->KR = 0xAAAAu;                          /* long outputs at 115200 */
    }
}

/* --------------------------------------------------------------- I2C */
static void i2c_hw_init(void)
{
    /* Standard mode 100 kHz at PCLK1 = 8 MHz (RM0008 26.6.8 / 26.6.9):
     * CCR = 8 MHz / (2 * 100 kHz) = 40, TRISE = 8 + 1 = 9 */
    I2C1->CR1 = 0;
    I2C1->CR2 = 8;
    I2C1->CCR = 40;
    I2C1->TRISE = 9;
    I2C1->CR1 = I2C_CR1_PE;
}
#include "i2c_v1_impl.h"

/* ------------------------------------------------------------- flash */
/* Last 4 KB of a 64 KB STM32F103C8: bank 0 = pages 60-61, bank 1 = 62-63
 * (1 KB pages, RM0008 3.3.3). The linker script ends the code at 60 KB. */
#define FLASH_STORE_BASE  0x0800F000u
#define FLASH_BANK_SIZE   2048u
#define FLASH_PAGE        1024u

uint32_t    hal_flash_bank_size(void) { return FLASH_BANK_SIZE; }
const void *hal_flash_bank_ptr(int bank) { return (const void *)(FLASH_STORE_BASE + (uint32_t)(bank & 1) * FLASH_BANK_SIZE); }

static void flash_unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK) { FLASH->KEYR = 0x45670123u; FLASH->KEYR = 0xCDEF89ABu; }
}
static bool flash_wait(void)
{
    uint32_t n = 2000000u;
    while (FLASH->SR & FLASH_SR_BSY) if (!--n) return false;
    bool ok = !(FLASH->SR & (FLASH_SR_PGERR | FLASH_SR_WRPRTERR));
    FLASH->SR = FLASH_SR_EOP | FLASH_SR_PGERR | FLASH_SR_WRPRTERR;   /* write 1 to clear */
    return ok;
}

bool hal_flash_erase(int bank)
{
    bool ok = true;
    flash_unlock();
    for (uint32_t p = 0; p < FLASH_BANK_SIZE; p += FLASH_PAGE) {
        IWDG->KR = 0xAAAAu;
        flash_wait();
        FLASH->CR |= FLASH_CR_PER;
        FLASH->AR = (uint32_t)hal_flash_bank_ptr(bank) + p;
        FLASH->CR |= FLASH_CR_STRT;
        ok &= flash_wait();
        FLASH->CR &= ~FLASH_CR_PER;
    }
    FLASH->CR |= FLASH_CR_LOCK;
    return ok;
}

bool hal_flash_write(int bank, uint32_t off, const void *data, uint32_t len)
{
    if ((len & 3u) || off + len > FLASH_BANK_SIZE) return false;
    const uint16_t *src = (const uint16_t *)data;
    volatile uint16_t *dst = (volatile uint16_t *)((uint32_t)hal_flash_bank_ptr(bank) + off);
    bool ok = true;
    flash_unlock();
    for (uint32_t i = 0; i < len / 2u; i++) {        /* half-word programming (PM0075) */
        flash_wait();
        FLASH->CR |= FLASH_CR_PG;
        dst[i] = src[i];
        ok &= flash_wait();
        FLASH->CR &= ~FLASH_CR_PG;
        if (dst[i] != src[i]) ok = false;
    }
    FLASH->CR |= FLASH_CR_LOCK;
    return ok;
}

/* ---------------------------------------------------------- watchdog */
void hal_watchdog_kick(void) { IWDG->KR = 0xAAAAu; }

static void iwdg_init(void)
{
    /* LSI 30..60 kHz (DS5319). /64 and reload 1250 -> 1.3 .. 2.7 s, 2 s typical */
    IWDG->KR = 0xCCCCu;            /* start (LSI switches on automatically) */
    IWDG->KR = 0x5555u;            /* unlock PR / RLR                       */
    IWDG->PR = 4u;                 /* /64                                   */
    IWDG->RLR = 1250u;
    while (IWDG->SR) {}
    IWDG->KR = 0xAAAAu;
}

/* ------------------------------------------------------------- misc */
static uint32_t s_reset_cause;
uint32_t hal_reset_cause(void) { return s_reset_cause; }
const char *hal_board_name(void) { return "STM32F103 (BG-F103)"; }

/* --------------------------------------------------------------- init */
void hal_init(void)
{
    uint32_t csr = RCC->CSR;
    s_reset_cause = ((csr & RCC_CSR_IWDGRSTF) ? 1u : 0u) | ((csr & RCC_CSR_PORRSTF) ? 2u : 0u) |
                    ((csr & RCC_CSR_PINRSTF) ? 4u : 0u);
    RCC->CSR |= RCC_CSR_RMVF;

    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPCEN |
                    RCC_APB2ENR_AFIOEN | RCC_APB2ENR_ADC1EN | RCC_APB2ENR_USART1EN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* JTAG off, SWD on: frees PA15, PB3, PB4 for the DIP switch (RM0008 9.4.2) */
    AFIO->MAPR = (AFIO->MAPR & ~AFIO_MAPR_SWJ_CFG) | AFIO_MAPR_SWJ_CFG_JTAGDISABLE;

    /* outputs: drive LOW before switching the pin to output (charger OFF) */
    pin_write(GPIOB, PIN_CHG_EN, false);
    pin_write(GPIOB, PIN_LOAD_EN, false);
    pin_write(GPIOB, PIN_BUZZER, false);
    pin_write(GPIOB, PIN_LED_RED, false);
    pin_write(GPIOB, PIN_LED_GREEN, false);
    pin_write(GPIOC, PIN_LED_HEART, true);
    gpio_cfg(GPIOB, PIN_CHG_EN, G_OUT_PP);
    gpio_cfg(GPIOB, PIN_LOAD_EN, G_OUT_PP);
    gpio_cfg(GPIOB, PIN_BUZZER, G_OUT_PP);
    gpio_cfg(GPIOB, PIN_LED_RED, G_OUT_PP);
    gpio_cfg(GPIOB, PIN_LED_GREEN, G_OUT_PP);
    gpio_cfg(GPIOC, PIN_LED_HEART, G_OUT_PP);

    for (unsigned p = 0; p <= 5; p++) gpio_cfg(GPIOA, p, G_ANALOG);
    pin_write(GPIOA, PIN_BUTTON, true);  gpio_cfg(GPIOA, PIN_BUTTON, G_IN_PULL);
    pin_write(GPIOA, PIN_SHOCK, true);   gpio_cfg(GPIOA, PIN_SHOCK, G_IN_PULL);
    for (int i = 0; i < 10; i++) {
        GPIO_TypeDef *g = k_dip_port[i] ? GPIOB : GPIOA;
        pin_write(g, k_dip_pin[i], true);
        gpio_cfg(g, k_dip_pin[i], G_IN_PULL);
    }

    /* USART1 PA9 TX / PA10 RX, 115200 8N1: BRR = 8 MHz / 115200 = 69.4 -> 69 (0.6 % error) */
    gpio_cfg(GPIOA, 9, G_AF_PP);
    gpio_cfg(GPIOA, 10, G_IN_FLOAT);
    USART1->BRR = 69;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    NVIC_SetPriority(USART1_IRQn, 2);
    NVIC_EnableIRQ(USART1_IRQn);

    /* I2C1 PB6 SCL / PB7 SDA, open drain, external 4.7 k pull-ups */
    gpio_cfg(GPIOB, 6, G_AF_OD);
    gpio_cfg(GPIOB, 7, G_AF_OD);
    i2c_hw_init();

    /* vibration switch: EXTI7 on PA7, falling edge (RM0008 10.2) */
    AFIO->EXTICR[1] &= ~AFIO_EXTICR2_EXTI7;          /* 0000 = port A */
    EXTI->FTSR |= 1u << PIN_SHOCK;
    EXTI->IMR  |= 1u << PIN_SHOCK;
    NVIC_SetPriority(EXTI9_5_IRQn, 3);
    NVIC_EnableIRQ(EXTI9_5_IRQn);

    adc_init();

    SysTick_Config(8000u);                           /* 1 ms at 8 MHz */
    NVIC_SetPriority(SysTick_IRQn, 1);
    iwdg_init();
}
