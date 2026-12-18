/**
 *
 * Warning this is Jens Bouwens own port of the original C++ to C, this implementaion is insiperd by and levrages the original file
 * Original license information can be found below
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

/*
 * Inital rough draft
 */

struct Inkplate10 {
	// figure out what goes here later
};

esp_err_t display1b(struct Inkplate10 *self, bool leaveOn) {
	esp_err_t ret = einkOn();
	if (ret != ESP_OK) {
		ESP_LOGI(TAG, "Display is not on!");
		return ret;
	};

	// clean goes here
};

void clean(uint8_t c, uint8_t rep) {
	einkOn();
	// treating the numbers here as magic constants for now.
	uint8_t data = 0;
	if (c == 0){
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
			hscanSart(send);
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
			vsacanEnd();
		};
		esp_rom_delay_us(230);
	};
};
