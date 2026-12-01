#ifndef CLOCK_HPP
#define CLOCK_HPP

namespace bsp
{
namespace clock
{
// Настраивает HSE/PLL 168 MHz с резервным HSI; вызывать до настройки таймеров и периферии.
void configure();
extern volatile bool
    usingHse; // Реальный источник PLL; используется в USB и индикации отказа кварца.
} // namespace clock
} // namespace bsp

#endif /* CLOCK_HPP */
