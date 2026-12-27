#pragma once

#define LGFX_USE_V1
#include <LovyanGFX.hpp>

// Hardware configuration for ESP32-2432S028R 2-USB (CYD2USB)
// Display: ST7789 240x320 on SPI2 (HSPI)
// Touch:   XPT2046 on SPI3 (VSPI), separate pins (bus_shared = false)
class LGFX_CYD2USB : public lgfx::LGFX_Device {
  lgfx::Panel_ST7789  _panel_instance;
  lgfx::Bus_SPI       _bus_instance;
  lgfx::Light_PWM     _light_instance;
  lgfx::Touch_XPT2046 _touch_instance;

public:
  LGFX_CYD2USB(void) {
    // 1. SPI Bus for Display (HSPI / SPI2_HOST)
    {
      auto cfg = _bus_instance.config();
      cfg.spi_host    = SPI2_HOST;
      cfg.spi_mode    = 0;
      cfg.freq_write  = 40000000;
      cfg.freq_read   = 16000000;
      cfg.spi_3wire   = false;
      cfg.use_lock    = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk    = 14;
      cfg.pin_mosi    = 13;
      cfg.pin_miso    = 12;
      cfg.pin_dc      = 2;
      _bus_instance.config(cfg);
      _panel_instance.setBus(&_bus_instance);
    }

    // 2. Display Panel (ST7789 on CYD2USB)
    {
      auto cfg = _panel_instance.config();
      cfg.pin_cs           = 15;
      cfg.pin_rst          = -1;
      cfg.pin_busy         = -1;
      cfg.panel_width      = 240;
      cfg.panel_height     = 320;
      cfg.memory_width     = 240;
      cfg.memory_height    = 320;
      cfg.offset_x         = 0;
      cfg.offset_y         = 0;
      cfg.offset_rotation  = 0;
      cfg.dummy_read_pixel = 8;
      cfg.dummy_read_bits  = 1;
      cfg.readable         = true;
      cfg.invert           = false;  // CYD2USB ST7789 typically uses inversion OFF
      cfg.rgb_order        = false;  // false = BGR order for CYD2USB ST7789
      cfg.dlen_16bit       = false;
      cfg.bus_shared       = false;
      _panel_instance.config(cfg);
    }

    // 3. Backlight (GPIO 21)
    {
      auto cfg = _light_instance.config();
      cfg.pin_bl      = 21;
      cfg.invert      = false;
      cfg.freq        = 12000;
      cfg.pwm_channel = 7;
      _light_instance.config(cfg);
      _panel_instance.setLight(&_light_instance);
    }

    // 4. Resistive Touch Controller (XPT2046 on separate SPI3 / VSPI_HOST)
    {
      auto cfg = _touch_instance.config();
      cfg.x_min           = 280;
      cfg.x_max           = 3880;
      cfg.y_min           = 240;
      cfg.y_max           = 3850;
      cfg.pin_int         = 36;
      cfg.bus_shared      = false;
      cfg.offset_rotation = 2;  // Typical alignment for CYD2USB landscape
      cfg.spi_host        = SPI3_HOST;
      cfg.freq            = 2000000;
      cfg.pin_sclk        = 25;
      cfg.pin_mosi        = 32;
      cfg.pin_miso        = 39;
      cfg.pin_cs          = 33;
      _touch_instance.config(cfg);
      _panel_instance.setTouch(&_touch_instance);
    }

    setPanel(&_panel_instance);
  }
};
