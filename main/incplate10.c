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


/*
 * Inital rough draft
 */

struct Inkplate10 {
	// figure out what goes here later
};

esp_err_t inkplate10_display1b(struct Inkplate10 *self, bool leaveOn) {
	esp_err_t ret = einkOn();
	if (ret != ESP_OK) {
		ESP_LOGI(TAG, "Display is not on!");
		return ret;
	};

	// clean goes here
};
