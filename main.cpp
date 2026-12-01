#include "board/Clock.hpp"
#include "Ili9488Display.hpp"
#include "SystemTimer.hpp"
#include "Xpt2046Touch.hpp"

namespace
{
using namespace display_touch;

constexpr uint16_t background = 0x10A3;
constexpr uint16_t grid = 0x21A8;
constexpr uint16_t accent = 0x2EFC;
constexpr uint16_t white = 0xF7FF;
constexpr int cell = 20;
constexpr int radius = 9;
constexpr uint16_t swatches[] = {0xFA69, 0xFDC6, 0x6EAB, 0x2EFC, 0x7C3F, 0xD37D};

SpiBus displaySpi;
SpiDmaWriter displayDma;
DisplayPins displayPins;
Ili9488Display lcd(displaySpi, displayDma, displayPins);
SpiBus touchSpi;
TouchPins touchPins;
Xpt2046Touch touch(touchSpi, touchPins);

void initDisplayAndTouch()
{
  lcd.setOrientation(Orientation::deg90);
  displayPins.init({{GPIOB, 12}, {GPIOC, 5}, nullptr});
  displaySpi.init({SPI2, {GPIOB, 13}, {GPIOB, 14}, {GPIOB, 15}, 5, 1});
  displayDma.init(displaySpi, {DMA1, DMA1_Stream4, 0, DMA1_Stream4_IRQn});
  lcd.init();

  touchPins.init({{GPIOB, 6}, {GPIOB, 7}});
  touchSpi.init({SPI1, {GPIOA, 5}, {GPIOA, 6}, {GPIOA, 7}, 5, 5});
  constexpr TouchCalibration calibration = {300, 3800, 300, 3800, false, false, true};
  touch.init(calibration, lcd.width(), lcd.height());
}

void drawBackground(DisplayDriver &lcd, int left, int top, int right, int bottom)
{
  if (left < 0)
    left = 0;
  if (top < 0)
    top = 0;
  if (right > lcd.width())
    right = lcd.width();
  if (bottom > lcd.height())
    bottom = lcd.height();
  if (left >= right || top >= bottom)
    return;

  lcd.fillRect(left, top, right - left, bottom - top, background);
  for (int x = (left + cell - 1) / cell * cell; x < right; x += cell)
    lcd.fillRect(x, top, 1, bottom - top, grid);
  for (int y = (top + cell - 1) / cell * cell; y < bottom; y += cell)
    lcd.fillRect(left, y, right - left, 1, grid);

  // Restore any portion of the color strip covered by the previous marker.
  constexpr int stripY = 298;
  constexpr int stripH = 10;
  const int y0 = top > stripY ? top : stripY;
  const int y1 = bottom < stripY + stripH ? bottom : stripY + stripH;
  if (y0 >= y1)
    return;
  for (int i = 0; i < 6; ++i)
  {
    const int start = 12 + i * 76;
    const int x0 = left > start ? left : start;
    const int x1 = right < start + 72 ? right : start + 72;
    if (x0 < x1)
      lcd.fillRect(x0, y0, x1 - x0, y1 - y0, swatches[i]);
  }
}

void marker(DisplayDriver &lcd, const TouchPoint &point)
{
  const int x = point.x;
  const int y = point.y;
  const int left = x < radius ? 0 : x - radius;
  const int top = y < radius ? 0 : y - radius;
  lcd.fillRect(left, y, x + radius + 1 - left, 1, accent);
  lcd.fillRect(x, top, 1, y + radius + 1 - top, accent);
  lcd.drawPixel(x, y, white);
}
} // namespace

extern "C" void SysTick_Handler()
{
  display_touch::SystemTimer::onInterrupt();
}

extern "C" void DMA1_Stream4_IRQHandler()
{
  display_touch::SpiDmaWriter::handleActiveInterrupt();
}

int main()
{
  bsp::clock::configure();
  display_touch::SystemTimer::init(1000);
  initDisplayAndTouch();
  drawBackground(lcd, 0, 0, lcd.width(), lcd.height());

  display_touch::TouchPoint previous{};
  for (;;)
  {
    const auto point = touch.readCalibrated();
    if (point.touched != previous.touched ||
        (point.touched && (point.x != previous.x || point.y != previous.y)))
    {
      if (previous.touched)
        drawBackground(lcd, previous.x - radius, previous.y - radius,
                       previous.x + radius + 1, previous.y + radius + 1);
      if (point.touched)
        marker(lcd, point);
      previous = point;
    }
    __WFI();
  }
}
