/**
 *
 * Warning this is Jens Bouwens own port of the original C++ to C, this
 * implementaion is insiperd by and levrages the original file Original license
 * information can be found below
 *
 * @file Inkplate10.cpp
 * @author Fran Fodor for Soldered
 * @brief Driver for Inkplate 10 board.
 *
 * https://github.com/SolderedElectronics/Inkplate-Esp-library
 * For more info about the product, please check:
 * https://docs.soldered.com/inkplate/
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include <stdint.h>
#include <string.h>
#include "incplate10.h"
#include "pins.h"
#include "waveforms.h"

/*
 * Inital rough draft
 */

esp_err_t display1b(struct Inkplate10 *self, bool leaveOn) {
  esp_err_t ret = einkOn();
  if (ret != ESP_OK) {
    ESP_LOGI(TAG, "Display is not on!");
    return ret;
  }

  clean(0, 1);
  clean(1, 18);
  clean(2, 1);
  clean(0, 18);
  clean(2, 1);
  clean(1, 18);
  clean(2, 1);
  clean(0, 18);
  clean(2, 1);

  memcpy(m_framebuffer, m_new_framebuffer, E_INK_WIDTH * E_INK_HEIGHT / 8);

  for (int k = 0; k < 5; k++) {
    uint32_t pos = (E_INK_HEIGHT * E_INK_WIDTH / 8) - 1;
    vscanStart();

    for (int i = 0; i < E_INK_HEIGHT; i++) {
      uint8_t dram = *(m_framebuffer + pos);
      uint8_t data = LUTB[(dram >> 4) & 0x0F];
      hscanStart(m_pinLUT[data]);
      data = LUTB[dram & 0x0F];
      GPIO.out_w1ts = m_pinLUT[data] | CL;
      GPIO.out_w1tc = DATA | CL;
      pos--;

      for (int j = 0; j < ((E_INK_WIDTH / 8) - 1); j++) {
        dram = *(m_framebuffer + pos);
        data = LUTB[(dram >> 4) & 0x0F];
        GPIO.out_w1ts = m_pinLUT[data] | CL;
        GPIO.out_w1tc = DATA | CL;
        data = LUTB[dram & 0x0F];
        GPIO.out_w1ts = m_pinLUT[data] | CL;
        GPIO.out_w1tc = DATA | CL;
        pos--;
      }
      GPIO.out_w1ts = CL;
      GPIO.out_w1tc = DATA | CL;
      vscanEnd();
    }
    esp_rom_delay_us(230);
  }

  clean(2, 2);
  clean(3, 1);
  vscanStart();

  if (!leaveOn)
    einkOff();

  m_blockPartial = false;
  return ESP_OK;
}

void clean(uint8_t c, uint8_t rep) {
  einkOn();
  // treating the numbers here as magic constants for now.
  uint8_t data = 0;
  if (c == 0) {
    data = 0B10101010;
  } else if (c == 1) {
    data = 0B01010101;
  } else if (c == 2) {
    data = 0B00000000;
  } else if (c == 3) {
    data = 0B11111111;
  }

  uint32_t send = m_pinLUT[data];
  for (int k = 0; k < rep; ++k) {
    vscanStart();
    for (int i = 0; i < E_INK_HEIGHT; ++i) {
      hscanStart(send);
      GPIO.out_w1ts = send | CL;
      GPIO.out_w1tc = CL;
      for (int j = 0; j < ((E_INK_WIDTH / 8) - 1); ++j) {
        GPIO.out_w1ts = CL;
        GPIO.out_w1tc = CL;
        GPIO.out_w1ts = CL;
        GPIO.out_w1tc = CL;
      };
      GPIO.out_w1ts = CL;
      GPIO.out_w1tc = CL;
      vscanEnd();
    };
    esp_rom_delay_us(230);
  };
}

void gpioInit() {
  pcal1_set_level(IO_NUM_B1, 0);

  pcal1_set_direction(VCOM, IO_MODE_OUTPUT);
  pcal1_set_direction(PWRUP, IO_MODE_OUTPUT);
  pcal1_set_direction(WAKEUP, IO_MODE_OUTPUT);
  pcal1_set_direction(GPIO0_ENABLE, IO_MODE_OUTPUT);
  pcal1_set_level(GPIO0_ENABLE, 1);

  pcal1_set_direction(IO_NUM_B6, IO_MODE_OUTPUT);
  pcal1_set_direction(IO_NUM_B7, IO_MODE_OUTPUT);
  pcal1_set_level(IO_NUM_B6, 0);
  pcal1_set_level(IO_NUM_B7, 0);

  gpio_set_direction(GPIO_NUM_12, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_13, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_14, GPIO_MODE_INPUT);
  gpio_set_direction(GPIO_NUM_15, GPIO_MODE_INPUT);

  pcal1_set_direction(SD_PMOS_PIN, IO_MODE_INPUT);

  gpio_set_direction(GPIO_NUM_0, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_32, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_33, GPIO_MODE_OUTPUT);
  pcal1_set_direction(OE, IO_MODE_OUTPUT);
  pcal1_set_direction(GMOD, IO_MODE_OUTPUT);
  pcal1_set_direction(SPV, IO_MODE_OUTPUT);

  gpio_set_direction(GPIO_NUM_4, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_5, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_18, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_19, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_23, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_25, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_26, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_27, GPIO_MODE_OUTPUT);

  pcal1_set_direction(IO_NUM_B2, IO_MODE_OUTPUT);
  pcal1_set_direction(IO_NUM_B3, IO_MODE_OUTPUT);
  pcal1_set_direction(IO_NUM_B4, IO_MODE_OUTPUT);
  pcal1_set_level(IO_NUM_B2, 0);
  pcal1_set_level(IO_NUM_B3, 0);
  pcal1_set_level(IO_NUM_B4, 0);

  pcal1_set_direction(IO_NUM_B1, IO_MODE_OUTPUT);
  pcal1_set_level(IO_NUM_B1, 0);

  for (uint32_t i = 0; i < 256; ++i)
    m_pinLUT[i] = ((i & 0x03) << 4) | (((i & 0x0C) >> 2) << 18) |
                  (((i & 0x10) >> 4) << 23) | (((i & 0xE0) >> 5) << 25);

  pcal2_set_port(IO_PORT_0, 0x00);
  pcal2_set_port(IO_PORT_1, 0x00);
  pcal2_set_port_direction(IO_PORT_0, 0x00);
  pcal2_set_port_direction(IO_PORT_1, 0x00);
}

void pinsAsOutputs() {
  gpio_set_direction(GPIO_NUM_0, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_32, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_33, GPIO_MODE_OUTPUT);

  pcal1_set_direction(OE, IO_MODE_OUTPUT);
  pcal1_set_direction(GMOD, IO_MODE_OUTPUT);
  pcal1_set_direction(SPV, IO_MODE_OUTPUT);

  gpio_set_direction(GPIO_NUM_4, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_5, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_18, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_19, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_23, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_25, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_26, GPIO_MODE_OUTPUT);
  gpio_set_direction(GPIO_NUM_27, GPIO_MODE_OUTPUT);
}

esp_err_t einkOn() {
	if (getPanelState())
		return ESP_OK;

	WAKEUP_SET;
	esp_rom_delay_us(5000);

	tps_enable_rails();
	tps_set_power_up_sequence(TPS_PWRUP_SEQ);
	tps_set_power_down_sequence(TPS_PWRUP_SEQ);

	pinsAsOutputs();
	LE_CLEAR;
	CL_CLEAR;

	SPH_SET;
	GMOD_SET;
	SPV_SET;
	CKV_CLEAR;
	OE_CLEAR;
	PWRUP_SET;
	setPanelState(true);

	if (!tps_wait_power_good(true)) {
		einkOff();
		return ESP_ERR_TIMEOUT;
	}

	ESP_LOGI(TAG, "Eink turned on.");

	VCOM_SET;
	OE_SET;
	return ESP_OK;
}
