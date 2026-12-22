/*
 * hal_stm32f4.c -- hal.h for the STM32F429 (1 MB or 2 MB flash parts, e.g.
 * STM32F429ZIT6 on NUCLEO-F429ZI, STM32F429VIT6). Register level.
 * Reference: RM0090 and DS9405 (docs/datasheets/).
 *
 * Same pins as the STM32F103 version (port/common/board_pins.h), so the same
 * wiring works on both. Clock: internal HSI 16 MHz, no PLL.
 *
 * NOT for the 32F429I-DISCOVERY kit as is: there PA1..PA7, PB0/PB1, PB12..14
 * and PC13 are wired to the LCD / SDRAM / gyro (docs/07_unconfirmed.md).
 */
#include "stm32f4xx.h"
#include "hal.h"
#include "board_pins.h"

uint32_t SystemCoreClock = 16000000u;

static volatile uint32_t s_ms;
void SysTick_Handler(void) { s_ms++; }
uint32_t hal_millis(void) { return s_ms; }
void hal_idle(void) { __WFI(); }

void SystemInit(void)
{
#if (__FPU_PRESENT == 1) && (__FPU_USED == 1)
    SCB->CPACR |= (3UL << 20) | (3UL << 22);       /* FPU access (compiler may use it) */
#endif
    RCC->CR |= RCC_CR_HSION;
    while (!(RCC->CR & RCC_CR_HSIRDY)) {}
    RCC->CFGR = 0;                                 /* HSI, all prescalers /1 */
    FLASH->ACR = FLASH_ACR_ICEN | FLASH_ACR_DCEN;  /* 0 wait states at 16 MHz */
}

/* -------------------------------------------------------------- GPIO */
enum { M_IN = 0, M_OUT = 1, M_AF = 2, M_AN = 3 };

static void gpio_cfg(GPIO_TypeDef *g, unsigned pin, unsigned mode, unsigned pull_up, unsigned od, unsigned af)
{
    g->MODER   = (g->MODER & ~(3u << (pin * 2))) | (mode << (pin * 2));
    g->PUPDR   = (g->PUPDR & ~(3u << (pin * 2))) | ((pull_up ? 1u : 0u) << (pin * 2));
    g->OTYPER  = (g->OTYPER & ~(1u << pin)) | ((od ? 1u : 0u) << pin);
    g->OSPEEDR &= ~(3u << (pin * 2));               /* low speed: less EMI */
    volatile uint32_t *afr = &g->AFR[pin >> 3];
    *afr = (*afr & ~(0xFu << ((pin & 7u) * 4))) | (af << ((pin & 7u) * 4));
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
    case OUT_LED_HEART: pin_write(GPIOC, PIN_LED_HEART, !on); break;
    default: break;
    }
}

bool hal_button(void) { return (GPIOA->IDR & (1u << PIN_BUTTON)) == 0; }

uint16_t hal_dip_read(void)
{
    uint16_t v = 0;
    for (int i = 0; i < 10; i++) {
        GPIO_TypeDef *g = k_dip_port[i] ? GPIOB : GPIOA;
        if (!(g->IDR & (1u << k_dip_pin[i]))) v |= (uint16_t)(1u << i);
    }
    return v;
}

static volatile uint16_t s_shock;
static volatile uint32_t s_shock_last;
void EXTI9_5_IRQHandler(void)
{
    if (EXTI->PR & (1u << PIN_SHOCK)) {
        EXTI->PR = 1u << PIN_SHOCK;
        if (s_ms - s_shock_last >= 5u) { s_shock++; s_shock_last = s_ms; }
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
            uint16_t v = adc_one((uint8_t)i);           /* PA0..PA5 = ADC123_IN0..IN5 */
            if (v == 0xFFFF) bad = true;
            sum += v;
        }
        raw[i] = bad ? (i >= ADC_NTC1 ? 4095 : 0) : (uint16_t)(sum / 16u);
    }
}

static void adc_init(void)
{
    ADC->CCR = 0;                                  /* ADCPRE = PCLK2 / 2 = 8 MHz */
    ADC1->SMPR2 = 0x3FFFFFFFu;                     /* 480 cycles on channels 0..9 */
    ADC1->SMPR1 = 0x07FFFFFFu;
    ADC1->CR1 = 0;                                 /* 12 bit                     */
    ADC1->CR2 = ADC_CR2_ADON;
    for (volatile int i = 0; i < 1000; i++) {}
}

/* -------------------------------------------------------------- UART */
#define RX_SIZE 64u
static volatile uint8_t s_rx[RX_SIZE];
static volatile uint8_t s_rx_head, s_rx_tail;

void USART1_IRQHandler(void)
{
    uint32_t sr = USART1->SR;
    if (sr & (USART_SR_RXNE | USART_SR_ORE)) {
        uint8_t ch = (uint8_t)USART1->DR;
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
        uint32_t n = 40000u;
        while (!(USART1->SR & USART_SR_TXE)) { if (!--n) return; }
        USART1->DR = (uint8_t)s[i];
        IWDG->KR = 0xAAAAu;
    }
}

/* --------------------------------------------------------------- I2C */
static void i2c_hw_init(void)
{
    /* 100 kHz at PCLK1 = 16 MHz: CCR = 16 MHz / 200 kHz = 80, TRISE = 17 */
    I2C1->CR1 = 0;
    I2C1->CR2 = 16;
    I2C1->CCR = 80;
    I2C1->TRISE = 17;
    I2C1->CR1 = I2C_CR1_PE;
}
#include "i2c_v1_impl.h"

/* ------------------------------------------------------------- flash */
/* Sectors 10 and 11, 128 KB each, at 0x080C0000 and 0x080E0000 (RM0090
 * table "Flash module organization", 1 MB and 2 MB parts). The linker
 * script ends the code at 768 KB. Only the first 2 KB of each sector are
 * used, so a compaction (erase) is as rare as on the F103. Erasing a
 * 128 KB sector stalls the CPU for 1 s typ., 2 s max (DS9405 Table 48,
 * PSIZE x32): the watchdog
 * is set to >= 5 s on this MCU (iwdg_init). */
#define FLASH_BANK_SIZE  2048u
static const uint32_t k_sector_addr[2] = { 0x080C0000u, 0x080E0000u };
static const uint32_t k_sector_num[2]  = { 10u, 11u };

uint32_t    hal_flash_bank_size(void) { return FLASH_BANK_SIZE; }
const void *hal_flash_bank_ptr(int bank) { return (const void *)k_sector_addr[bank & 1]; }

static void flash_unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK) { FLASH->KEYR = 0x45670123u; FLASH->KEYR = 0xCDEF89ABu; }
}
#define FLASH_ERR (FLASH_SR_PGSERR | FLASH_SR_PGPERR | FLASH_SR_PGAERR | FLASH_SR_WRPERR)
static bool flash_wait(void)
{
    uint32_t n = 40000000u;
    while (FLASH->SR & FLASH_SR_BSY) if (!--n) return false;
    bool ok = !(FLASH->SR & FLASH_ERR);
    FLASH->SR = FLASH_ERR | FLASH_SR_EOP;
    return ok;
}

bool hal_flash_erase(int bank)
{
    flash_unlock();
    IWDG->KR = 0xAAAAu;
    flash_wait();
    FLASH->CR = FLASH_CR_PSIZE_1 | FLASH_CR_SER | (k_sector_num[bank & 1] << FLASH_CR_SNB_Pos);
    FLASH->CR |= FLASH_CR_STRT;
    bool ok = flash_wait();
    FLASH->CR = FLASH_CR_LOCK;
    /* the instruction / data caches may hold old flash contents */
    FLASH->ACR &= ~(FLASH_ACR_ICEN | FLASH_ACR_DCEN);
    FLASH->ACR |= FLASH_ACR_ICRST | FLASH_ACR_DCRST;
    FLASH->ACR &= ~(FLASH_ACR_ICRST | FLASH_ACR_DCRST);
    FLASH->ACR |= FLASH_ACR_ICEN | FLASH_ACR_DCEN;
    IWDG->KR = 0xAAAAu;
    return ok;
}

bool hal_flash_write(int bank, uint32_t off, const void *data, uint32_t len)
{
    if ((len & 3u) || off + len > FLASH_BANK_SIZE) return false;
    const uint32_t *src = (const uint32_t *)data;
    volatile uint32_t *dst = (volatile uint32_t *)(k_sector_addr[bank & 1] + off);
    bool ok = true;
    flash_unlock();
    for (uint32_t i = 0; i < len / 4u; i++) {      /* 32-bit programming, VDD 2.7..3.6 V */
        flash_wait();
        FLASH->CR = FLASH_CR_PSIZE_1 | FLASH_CR_PG;
        dst[i] = src[i];
        ok &= flash_wait();
        if (dst[i] != src[i]) ok = false;
    }
    FLASH->CR = FLASH_CR_LOCK;
    return ok;
}

/* ---------------------------------------------------------- watchdog */
void hal_watchdog_kick(void) { IWDG->KR = 0xAAAAu; }

static void iwdg_init(void)
{
    /* LSI 17..47 kHz (DS9405). /64, reload 4000 -> 5.4 .. 15 s (8 s typical):
     * longer than the worst-case 128 KB sector erase. */
    IWDG->KR = 0xCCCCu;
    IWDG->KR = 0x5555u;
    IWDG->PR = 4u;
    IWDG->RLR = 4000u;
    while (IWDG->SR) {}
    IWDG->KR = 0xAAAAu;
}

static uint32_t s_reset_cause;
uint32_t hal_reset_cause(void) { return s_reset_cause; }
const char *hal_board_name(void) { return "STM32F429 (BG-F429)"; }

void hal_init(void)
{
    uint32_t csr = RCC->CSR;
    s_reset_cause = ((csr & RCC_CSR_IWDGRSTF) ? 1u : 0u) | ((csr & RCC_CSR_PORRSTF) ? 2u : 0u) |
                    ((csr & RCC_CSR_PINRSTF) ? 4u : 0u) | ((csr & RCC_CSR_BORRSTF) ? 8u : 0u);
    RCC->CSR |= RCC_CSR_RMVF;

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN | RCC_APB2ENR_USART1EN | RCC_APB2ENR_SYSCFGEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    __DSB();

    pin_write(GPIOB, PIN_CHG_EN, false);
    pin_write(GPIOB, PIN_LOAD_EN, false);
    pin_write(GPIOB, PIN_BUZZER, false);
    pin_write(GPIOB, PIN_LED_RED, false);
    pin_write(GPIOB, PIN_LED_GREEN, false);
    pin_write(GPIOC, PIN_LED_HEART, true);
    gpio_cfg(GPIOB, PIN_CHG_EN, M_OUT, 0, 0, 0);
    gpio_cfg(GPIOB, PIN_LOAD_EN, M_OUT, 0, 0, 0);
    gpio_cfg(GPIOB, PIN_BUZZER, M_OUT, 0, 0, 0);
    gpio_cfg(GPIOB, PIN_LED_RED, M_OUT, 0, 0, 0);
    gpio_cfg(GPIOB, PIN_LED_GREEN, M_OUT, 0, 0, 0);
    gpio_cfg(GPIOC, PIN_LED_HEART, M_OUT, 0, 0, 0);

    for (unsigned p = 0; p <= 5; p++) gpio_cfg(GPIOA, p, M_AN, 0, 0, 0);
    gpio_cfg(GPIOA, PIN_BUTTON, M_IN, 1, 0, 0);
    gpio_cfg(GPIOA, PIN_SHOCK, M_IN, 1, 0, 0);
    /* DIP pins: PA15, PB3, PB4 leave their JTAG function when set to input
     * (SWD on PA13/PA14 stays available) */
    for (int i = 0; i < 10; i++)
        gpio_cfg(k_dip_port[i] ? GPIOB : GPIOA, k_dip_pin[i], M_IN, 1, 0, 0);

    /* USART1 PA9/PA10, AF7. BRR = 16 MHz / 115200 = 138.9 -> 139 (0.08 % error) */
    gpio_cfg(GPIOA, 9, M_AF, 0, 0, 7);
    gpio_cfg(GPIOA, 10, M_AF, 1, 0, 7);
    USART1->BRR = 139;
    USART1->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
    NVIC_SetPriority(USART1_IRQn, 2);
    NVIC_EnableIRQ(USART1_IRQn);

    /* I2C1 PB6/PB7, AF4, open drain */
    gpio_cfg(GPIOB, 6, M_AF, 0, 1, 4);
    gpio_cfg(GPIOB, 7, M_AF, 0, 1, 4);
    i2c_hw_init();

    /* EXTI7 <- PA7 (SYSCFG_EXTICR2 bits 15:12 = 0000) */
    SYSCFG->EXTICR[1] &= ~SYSCFG_EXTICR2_EXTI7;
    EXTI->FTSR |= 1u << PIN_SHOCK;
    EXTI->IMR  |= 1u << PIN_SHOCK;
    NVIC_SetPriority(EXTI9_5_IRQn, 3);
    NVIC_EnableIRQ(EXTI9_5_IRQn);

    adc_init();
    SysTick_Config(16000u);
    NVIC_SetPriority(SysTick_IRQn, 1);
    iwdg_init();
}
