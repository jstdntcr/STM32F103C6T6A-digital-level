#include "main.h"
#include "i2c_scanner.h"
#include "digital_level.h"

volatile uint32_t milliseconds = 0u;

static void clock_init(void)
{
    /* HSI is the STM32 internal 8 MHz oscillator. */
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0u)
    {
    }

    /* Select HSI as the system clock source. */
    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI)
    {
    }

    /* AHB, APB1 and APB2 prescalers are 1: all buses run at 8 MHz. */
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    SystemCoreClock = CPU_CLOCK_HZ;
}

static void systick_init(void)
{
    /* 8000 CPU cycles = 1 ms. The counter counts down to zero inclusive. */
    SysTick->LOAD = CPU_CLOCK_HZ / 1000u - 1u;
    SysTick->VAL = 0u;

    /* Use the core clock, enable the interrupt and start the timer. */
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_TICKINT_Msk |
                    SysTick_CTRL_ENABLE_Msk;
}

void delay_ms(uint32_t duration)
{
    const uint32_t start = milliseconds;
    while (milliseconds - start < duration)
    {
    }
}

int main(void)
{
    clock_init();
    systick_init();

    while (1)
    {
        i2c_scanner_start();
        while (i2c_scan_result.state == I2C_SCAN_RUNNING)
        {
            i2c_scanner_poll();
        }

        if (i2c_scan_result.state == I2C_SCAN_COMPLETE)
        {
            digital_level_run();
        }

        /* If the connection is lost, wait and try to restore communication. */
        delay_ms(500u);
    }
}
