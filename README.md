# ILI9488 + XPT2046 Demo for STM32F407

Пример для платы на **STM32F407VGT6** с кварцем **8 МГц** и SPI‑модулем **3,5″ ILI9488 / XPT2046** (480 × 320). После запуска дисплей показывает сетку и цветовую шкалу. При касании появляется перекрестие, которое следует за пальцем.

Сборка подключает драйверы из двух репозиториев. [ILI9488-STM32F4](https://github.com/survive-in-night/ILI9488-STM32F4) отвечает за дисплей, [XPT2046-STM32F4](https://github.com/survive-in-night/XPT2046-STM32F4) — за тач.

![Плата STM32F407VGT6 и подключение дисплея с тачем по двум SPI](docs/wiring.svg)

## Подключение

| ILI9488 · SPI2 | STM32 | XPT2046 · SPI1 | STM32 |
| --- | --- | --- | --- |
| SCK | PB13 | T_CLK | PA5 |
| SDO / MISO | PB14 | T_DO | PA6 |
| SDI / MOSI | PB15 | T_DIN | PA7 |
| CS | PB12 | T_CS | PB6 |
| DC / RS | PC5 | T_IRQ | PB7 |
| RESET | 3,3 В | | |

Общий GND обязателен. Пример использует сигналы 3,3 В; питание и линию LED подключайте по маркировке своего модуля. PA13 и PA14 остаются за ST‑Link (SWD).

## Сборка

Нужны CMake ≥ 3.20, Ninja, Git и GNU Arm Embedded Toolchain (`arm-none-eabi-gcc` и `arm-none-eabi-g++` в PATH).

```sh
cmake -S . -B build -G Ninja "-DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Прошейте `build/display-touch.elf` через STM32CubeProgrammer и ST‑Link. Если перекрестие смещено или движется зеркально, поправьте `calibration` в [main.cpp](main.cpp).
