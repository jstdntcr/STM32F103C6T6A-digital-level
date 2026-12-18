#include "main.h"
#include "i2c_scanner.h"
#include "digital_level.h"

volatile uint32_t milliseconds = 0u;

static void clock_init(void)
{
    /* HSI — внутренний генератор STM32 на 8 МГц. */
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0u)
    {
    }

    /* Выбираем HSI в качестве системной частоты. */
    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI)
    {
    }

    /* Делители AHB, APB1 и APB2 равны 1: все шины работают на 8 МГц. */
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    SystemCoreClock = CPU_CLOCK_HZ;
}

static void systick_init(void)
{
    /* 8000 тактов процессора = 1 мс. Счётчик считает до нуля включительно. */
    SysTick->LOAD = CPU_CLOCK_HZ / 1000u - 1u;
    SysTick->VAL = 0u;

    /* Источник частоты — ядро; разрешаем прерывание и запускаем таймер. */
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

        /* При потере контакта ждём и пробуем восстановить соединение. */
        delay_ms(500u);
    }
}
