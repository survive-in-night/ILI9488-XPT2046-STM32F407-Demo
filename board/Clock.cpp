#include "Clock.hpp"
#include "ClockConfig.h"

#include "stm32f4xx.h"

namespace
{
constexpr uint32_t kHsiPllM = 8U;                   // Резервный HSI: 16/8 = 2 MHz на вход PLL.
constexpr uint32_t kHsePllM = HSE_VALUE / 2000000U; // Кварц 8 MHz: 8/4 = те же 2 MHz.
static_assert(HSE_VALUE == 8000000U, "This board is configured for the 8 MHz Y2 crystal");
constexpr uint32_t kPllN = 168U;
constexpr uint32_t kPllPDiv2Bits = 0U;
constexpr uint32_t kPllQ = 7U;
} // namespace

namespace bsp
{
namespace clock
{
volatile bool usingHse =
    false; // SWD показывает фактически выбранный источник, а не только настройку.
volatile uint32_t hseStartupCycles = 0; // Время старта в тактах HSI (16 MHz).

void configure()
{
  /* HSI нужен для безопасного старта и перенастройки PLL; рабочим источником станет HSE. */
  RCC->CR |= RCC_CR_HSION;
  while ((RCC->CR & RCC_CR_HSIRDY) == 0U)
  {
  }

  /* RCC_CR.PLLON=0: выключаем PLL перед изменением RCC_PLLCFGR. В STM32F4
     коэффициенты PLL можно менять только при остановленном PLL. */
  /* A debugger/core-only restart can leave SYSCLK on PLL. Switch away
     before disabling it, otherwise PLLRDY can remain set indefinitely. */
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_HSI;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI)
  {
  }
  RCC->CR &= ~RCC_CR_PLLON;
  while ((RCC->CR & RCC_CR_PLLRDY) != 0U)
  {
  }

  RCC->CFGR = 0; // Пока SYSCLK=HSI, убираем делители AHB/APB: ядро точно работает на 16 MHz.
  CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
  DWT->CTRL |=
      DWT_CTRL_CYCCNTENA_Msk; // Аппаратный счётчик задаёт timeout независимо от -O0/-Os/-O3.
  RCC->CR &= ~RCC_CR_HSEON;
  while (RCC->CR & RCC_CR_HSERDY)
  {
  } // После остановки разрешено менять режим HSEBYP.
  RCC->CR &=
      ~RCC_CR_HSEBYP; // На плате пассивный кварц, а не внешний генератор прямоугольных импульсов.
  const uint32_t started = DWT->CYCCNT;
  RCC->CR |= RCC_CR_HSEON;
  while (!(RCC->CR & RCC_CR_HSERDY) && DWT->CYCCNT - started < 1600000U)
  {
  }
  hseStartupCycles = DWT->CYCCNT - started; // Не более 100 ms ожидания кварца при HSI=16 MHz.
  usingHse = (RCC->CR & RCC_CR_HSERDY) != 0;
  if (!usingHse)
    RCC->CR &= ~RCC_CR_HSEON; // При неисправном кварце сохраняем рабочие 168/48 MHz от HSI.

  /* RCC_APB1ENR.PWREN=1: включаем блок PWR, чтобы получить доступ к PWR_CR.
     PWR_CR.VOS=1: Scale 1, режим питания для частоты ядра до 168 MHz. */
  RCC->APB1ENR |= RCC_APB1ENR_PWREN;
  (void)RCC->APB1ENR;
  PWR->CR |= PWR_CR_VOS;

  /* FLASH_ACR:
     ICEN=1  - instruction cache включен.
     DCEN=1  - data cache включен.
     PRFTEN=1 - prefetch включен.
     LATENCY=5WS - 5 wait states, требуются для 168 MHz при питании 3.3 V. */
  FLASH->ACR = FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_5WS;

  /* RCC_CFGR:
     HPRE_DIV1  - AHB = SYSCLK = 168 MHz.
     PPRE1_DIV4 - APB1 = 42 MHz, в пределах ограничения APB1.
     PPRE2_DIV2 - APB2 = 84 MHz. */
  RCC->CFGR = RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;

  /* RCC_PLLCFGR:
     PLLM=4 для HSE 8 MHz, либо 8 для резервного HSI 16 MHz: вход PLL = 2 MHz.
     PLLN=168: VCO = 2 MHz * 168 = 336 MHz.
     PLLP=00: делитель /2, SYSCLK = 336/2 = 168 MHz.
     PLLSRC=1 выбирает готовый HSE; 0 оставляет HSI только при отказе старта кварца.
     PLLQ=7: 336/7 = 48 MHz.
     Частота SYSCLK остаётся 168 MHz: её задаёт другой выход PLLP. */
  RCC->PLLCFGR = ((usingHse ? kHsePllM : kHsiPllM) << RCC_PLLCFGR_PLLM_Pos) |
                 (kPllN << RCC_PLLCFGR_PLLN_Pos) | (kPllPDiv2Bits << RCC_PLLCFGR_PLLP_Pos) |
                 (usingHse ? RCC_PLLCFGR_PLLSRC_HSE : RCC_PLLCFGR_PLLSRC_HSI) |
                 (kPllQ << RCC_PLLCFGR_PLLQ_Pos);

  /* RCC_CR.PLLON=1: запускаем PLL и ждем RCC_CR.PLLRDY=1. */
  RCC->CR |= RCC_CR_PLLON;
  while ((RCC->CR & RCC_CR_PLLRDY) == 0U)
  {
  }

  /* RCC_CFGR.SW=10: выбираем PLL системной частотой.
     RCC_CFGR.SWS=10 подтверждает, что переключение уже произошло. */
  RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
  while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
  {
  }

  SystemCoreClockUpdate();
}
} // namespace clock
} // namespace bsp
