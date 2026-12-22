/*
 * i2c_v1_impl.h -- polling I2C master for the "v1" I2C peripheral that the
 * STM32F1 and STM32F4 share (same registers: RM0008 chapter 26, RM0090
 * chapter 27). Included by each port's HAL with the right device header.
 *
 * The read sequences for 1, 2 and >2 bytes follow the reference manual
 * ("Master receiver", methods for N = 1, N = 2, N > 2) because this
 * peripheral needs ACK/STOP to be set at exact moments.
 * Every wait has a time-out; on any error the bus is released and the
 * peripheral reset, so a broken sensor cable can never hang the firmware
 * (the protection engine treats a missing sensor as F_SENSOR_ENV).
 */
#define I2C_TIMEOUT  20000u     /* loop iterations, ~10 ms at 8..16 MHz */

static void i2c_hw_init(void);   /* provided by the port: clocks, pins, timing */

static bool i2c_wait_sr1(uint32_t mask)
{
    uint32_t n = I2C_TIMEOUT;
    while (!(I2C1->SR1 & mask)) {
        if (I2C1->SR1 & (I2C_SR1_AF | I2C_SR1_BERR | I2C_SR1_ARLO)) return false;
        if (!--n) return false;
    }
    return true;
}

static void i2c_fail(void)
{
    I2C1->CR1 |= I2C_CR1_STOP;
    I2C1->SR1 = 0;
    I2C1->CR1 |= I2C_CR1_SWRST;       /* reset the peripheral ...        */
    I2C1->CR1 &= ~I2C_CR1_SWRST;
    i2c_hw_init();                    /* ... and set it up again         */
}

static bool i2c_start(uint8_t addr_rw)
{
    uint32_t n = I2C_TIMEOUT;
    I2C1->CR1 |= I2C_CR1_START;
    while (!(I2C1->SR1 & I2C_SR1_SB)) if (!--n) return false;
    I2C1->DR = addr_rw;
    if (!i2c_wait_sr1(I2C_SR1_ADDR)) return false;
    return true;
}

bool hal_i2c_write(uint8_t addr, const uint8_t *data, size_t len)
{
    uint32_t n = I2C_TIMEOUT;
    while (I2C1->SR2 & I2C_SR2_BUSY) if (!--n) { i2c_fail(); return false; }
    if (!i2c_start((uint8_t)(addr << 1))) { i2c_fail(); return false; }
    (void)I2C1->SR2;                                 /* clear ADDR */
    for (size_t i = 0; i < len; i++) {
        if (!i2c_wait_sr1(I2C_SR1_TXE)) { i2c_fail(); return false; }
        I2C1->DR = data[i];
    }
    if (!i2c_wait_sr1(I2C_SR1_BTF)) { i2c_fail(); return false; }
    I2C1->CR1 |= I2C_CR1_STOP;
    return true;
}

bool hal_i2c_read_reg(uint8_t addr, uint8_t reg, uint8_t *data, size_t len)
{
    if (!len) return true;
    uint32_t n = I2C_TIMEOUT;
    while (I2C1->SR2 & I2C_SR2_BUSY) if (!--n) { i2c_fail(); return false; }

    /* write the register address */
    if (!i2c_start((uint8_t)(addr << 1))) { i2c_fail(); return false; }
    (void)I2C1->SR2;
    if (!i2c_wait_sr1(I2C_SR1_TXE)) { i2c_fail(); return false; }
    I2C1->DR = reg;
    if (!i2c_wait_sr1(I2C_SR1_BTF)) { i2c_fail(); return false; }

    /* repeated start, read */
    if (len == 2) I2C1->CR1 |= I2C_CR1_ACK | I2C_CR1_POS;
    else          I2C1->CR1 |= I2C_CR1_ACK;
    if (!i2c_start((uint8_t)((addr << 1) | 1u))) { I2C1->CR1 &= ~I2C_CR1_POS; i2c_fail(); return false; }

    if (len == 1) {
        I2C1->CR1 &= ~I2C_CR1_ACK;
        __disable_irq();
        (void)I2C1->SR2;                             /* clear ADDR */
        I2C1->CR1 |= I2C_CR1_STOP;
        __enable_irq();
        if (!i2c_wait_sr1(I2C_SR1_RXNE)) { i2c_fail(); return false; }
        data[0] = (uint8_t)I2C1->DR;
        return true;
    }
    if (len == 2) {
        __disable_irq();
        (void)I2C1->SR2;
        I2C1->CR1 &= ~I2C_CR1_ACK;
        __enable_irq();
        if (!i2c_wait_sr1(I2C_SR1_BTF)) { I2C1->CR1 &= ~I2C_CR1_POS; i2c_fail(); return false; }
        __disable_irq();
        I2C1->CR1 |= I2C_CR1_STOP;
        data[0] = (uint8_t)I2C1->DR;
        __enable_irq();
        data[1] = (uint8_t)I2C1->DR;
        I2C1->CR1 &= ~I2C_CR1_POS;
        return true;
    }
    /* len > 2 */
    (void)I2C1->SR2;
    size_t i = 0;
    while (len - i > 3) {
        if (!i2c_wait_sr1(I2C_SR1_RXNE)) { i2c_fail(); return false; }
        data[i++] = (uint8_t)I2C1->DR;
    }
    /* 3 bytes left: N-2 in DR, N-1 in shift register after BTF */
    if (!i2c_wait_sr1(I2C_SR1_BTF)) { i2c_fail(); return false; }
    I2C1->CR1 &= ~I2C_CR1_ACK;
    __disable_irq();
    data[i++] = (uint8_t)I2C1->DR;
    if (!i2c_wait_sr1(I2C_SR1_BTF)) { __enable_irq(); i2c_fail(); return false; }
    I2C1->CR1 |= I2C_CR1_STOP;
    data[i++] = (uint8_t)I2C1->DR;
    __enable_irq();
    if (!i2c_wait_sr1(I2C_SR1_RXNE)) { i2c_fail(); return false; }
    data[i++] = (uint8_t)I2C1->DR;
    return true;
}
