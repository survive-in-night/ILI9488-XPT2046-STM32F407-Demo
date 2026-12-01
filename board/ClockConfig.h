#pragma once
/* Y2 = 8M на схеме этой STM32F407 платы. Значение требуется и настройке PLL,
 * и CMSIS SystemCoreClockUpdate(); иначе CMSIS может принять кварц за 25 MHz. */
#ifndef HSE_VALUE
#define HSE_VALUE 8000000U
#endif
