/**
 * @file pcal.c
 * @brief Driver for PCAL6416A IO expander.
 *
 * Machine-translated from the C++ Inkplate ESP-IDF component:
 *   src/features/PCAL.cpp
 *   https://github.com/SolderedElectronics/Inkplate-ESP-IDF-component
 *
 * DISCLAIMER: This is a machine-assisted C++ -> C translation, not a
 * hand-reviewed rewrite. Numbers, macros and register values are copied
 * verbatim from the C++ source.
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

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "pcal.h"

static const char *TAG = "ESP_PCAL";

/* private methods of the C++ class, forward declared here */
static void pcal_pin_to_reg_bit(IOPin_t pin, uint8_t baseReg, uint8_t *reg,
                                uint8_t *bit);
static bool pcal_check_blocked_pins(pcal_t *self, IOPin_t pin);
static esp_err_t pcal_write_pin(pcal_t *self, uint8_t reg, uint8_t val);
static uint8_t pcal_read_pin(pcal_t *self, uint8_t reg);

/* -------------------------------------------------------------------------- */
/*                              Public functions                              */
/* -------------------------------------------------------------------------- */

/* PCAL::PCAL() */
void pcal_init(pcal_t *self, uint8_t addr, i2c_t *i2c) {
  ESP_ERROR_CHECK(i2c_add_device(i2c, addr, &self->m_devHandle));

  self->m_blockedPins = 0;

  ESP_LOGI(TAG, "I2C initilization finished!");
}

/* PCAL::setLevel() */
esp_err_t pcal_set_level(pcal_t *self, IOPin_t pin, uint8_t level,
                         bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  // check if pin is set as input
  uint8_t cfgReg, cfgBit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_CFGPORT0, &cfgReg, &cfgBit);
  if ((pcal_read_pin(self, cfgReg) >> cfgBit) & 1)
    return ESP_ERR_INVALID_STATE;

  uint8_t reg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_OUTPORT0, &reg, &bit);

  uint8_t val = pcal_read_pin(self, reg);
  if (level)
    val |= (1 << bit);
  else
    val &= ~(1 << bit);

  return pcal_write_pin(self, reg, val);
}

/* PCAL::getLevel() */
int pcal_get_level(pcal_t *self, IOPin_t pin, bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  uint8_t reg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_INPORT0, &reg, &bit);

  return (pcal_read_pin(self, reg) >> bit) & 1;
}

/* PCAL::setPort() */
esp_err_t pcal_set_port(pcal_t *self, IOPort_t port, uint8_t value) {
  uint8_t reg = (port == IO_PORT_0) ? PCAL6416A_OUTPORT0 : PCAL6416A_OUTPORT1;
  return pcal_write_pin(self, reg, value);
}

/* PCAL::getPort() */
int pcal_get_port(pcal_t *self, IOPort_t port) {
  uint8_t reg = (port == IO_PORT_0) ? PCAL6416A_INPORT0 : PCAL6416A_INPORT1;
  return pcal_read_pin(self, reg);
}

/* PCAL::setPortDirection() */
esp_err_t pcal_set_port_direction(pcal_t *self, IOPort_t port, uint8_t mask) {
  uint8_t reg = (port == IO_PORT_0) ? PCAL6416A_CFGPORT0 : PCAL6416A_CFGPORT1;
  return pcal_write_pin(self, reg, mask);
}

/* PCAL::setDirection() */
esp_err_t pcal_set_direction(pcal_t *self, IOPin_t pin, IOMode_t mode,
                             bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  uint8_t reg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_CFGPORT0, &reg, &bit);

  // 1 = input, 0 = output
  uint8_t val = pcal_read_pin(self, reg);
  if (mode == IO_MODE_INPUT)
    val |= (1 << bit);
  else
    val &= ~(1 << bit);

  return pcal_write_pin(self, reg, val);
}

/* PCAL::setPullMode() */
esp_err_t pcal_set_pull_mode(pcal_t *self, IOPin_t pin,
                             IOPullMode_t pullMode, bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  uint8_t enReg, selReg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_PUPDEN_REG0, &enReg, &bit);
  pcal_pin_to_reg_bit(pin, PCAL6416A_PUPDSEL_REG0, &selReg, &bit);

  // enable the pull resistor for this pin
  uint8_t enVal = pcal_read_pin(self, enReg);
  enVal |= (1 << bit);
  esp_err_t ret = pcal_write_pin(self, enReg, enVal);
  if (ret != ESP_OK)
    return ret;

  // select pull-up (1) or pull-down (0)
  uint8_t selVal = pcal_read_pin(self, selReg);
  if (pullMode == IO_PULLUP)
    selVal |= (1 << bit);
  else
    selVal &= ~(1 << bit);

  return pcal_write_pin(self, selReg, selVal);
}

/* PCAL::setPolarityInversion() */
esp_err_t pcal_set_polarity_inversion(pcal_t *self, IOPin_t pin, bool invert,
                                      bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  uint8_t reg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_POLINVPORT0, &reg, &bit);

  uint8_t val = pcal_read_pin(self, reg);
  if (invert)
    val |= (1 << bit);
  else
    val &= ~(1 << bit);

  return pcal_write_pin(self, reg, val);
}

/* PCAL::setInputLatch() */
esp_err_t pcal_set_input_latch(pcal_t *self, IOPin_t pin, bool latch,
                               bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  uint8_t reg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_INLAT_REG0, &reg, &bit);

  uint8_t val = pcal_read_pin(self, reg);
  if (latch)
    val |= (1 << bit);
  else
    val &= ~(1 << bit);

  return pcal_write_pin(self, reg, val);
}

/* PCAL::setOutputMode() */
esp_err_t pcal_set_output_mode(pcal_t *self, IOPort_t port,
                               IOOutputMode_t mode) {
  uint8_t bit = (port == IO_PORT_0) ? 0 : 1;

  uint8_t val = pcal_read_pin(self, PCAL6416A_OUTPORT_CONF);
  if (mode == IO_OPEN_DRAIN)
    val |= (1 << bit);
  else
    val &= ~(1 << bit);

  return pcal_write_pin(self, PCAL6416A_OUTPORT_CONF, val);
}

/* PCAL::setDriveStrength() */
esp_err_t pcal_set_drive_strength(pcal_t *self, IOPin_t pin,
                                  IODriveStrength_t strength, bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  // two registers per port (pins 0-3 in first, pins 4-7 in second)
  uint8_t pinIndex = pin % 8; // pin index within its port
  uint8_t baseReg =
      (pin >= IO_NUM_B0) ? PCAL6416A_OUTDRVST_REG10 : PCAL6416A_OUTDRVST_REG00;
  uint8_t reg = baseReg + (pinIndex / 4);
  uint8_t shift = (pinIndex % 4) * 2;

  uint8_t val = pcal_read_pin(self, reg);
  val &= ~(0x03 << shift);
  val |= ((uint8_t)strength << shift);

  return pcal_write_pin(self, reg, val);
}

/* PCAL::interruptEnable() */
esp_err_t pcal_interrupt_enable(pcal_t *self, IOPin_t pin, bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  uint8_t reg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_INTMSK_REG0, &reg, &bit);

  // 0 = interrupt enabled, 1 = masked
  uint8_t val = pcal_read_pin(self, reg);
  val &= ~(1 << bit);

  return pcal_write_pin(self, reg, val);
}

/* PCAL::interruptDisable() */
esp_err_t pcal_interrupt_disable(pcal_t *self, IOPin_t pin, bool bypass) {
  if (!bypass && pcal_check_blocked_pins(self, pin))
    return ESP_ERR_INVALID_ARG;

  uint8_t reg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_INTMSK_REG0, &reg, &bit);

  // 1 = masked (disabled)
  uint8_t val = pcal_read_pin(self, reg);
  val |= (1 << bit);

  return pcal_write_pin(self, reg, val);
}

/* PCAL::getInterrupt() */
bool pcal_get_interrupt(pcal_t *self, IOPin_t pin) {
  uint8_t reg, bit;
  pcal_pin_to_reg_bit(pin, PCAL6416A_INTSTAT_REG0, &reg, &bit);

  return (pcal_read_pin(self, reg) >> bit) & 1;
}

/* PCAL::blockPin() */
esp_err_t pcal_block_pin(pcal_t *self, IOPin_t pin) {
  self->m_blockedPins |= (1 << pin);
  return ESP_OK;
}

/* PCAL::unblockPin() */
esp_err_t pcal_unblock_pin(pcal_t *self, IOPin_t pin) {
  self->m_blockedPins &= ~(1 << pin);
  return ESP_OK;
}

/* -------------------------------------------------------------------------- */
/*                              Private functions                             */
/* -------------------------------------------------------------------------- */

/* PCAL::pinToRegBit() */
static void pcal_pin_to_reg_bit(IOPin_t pin, uint8_t baseReg, uint8_t *reg,
                                uint8_t *bit) {
  *reg = baseReg + (pin >= IO_NUM_B0 ? 1 : 0);
  *bit = pin % 8;
}

/* PCAL::checkBlockedPins() */
static bool pcal_check_blocked_pins(pcal_t *self, IOPin_t pin) {
  return (self->m_blockedPins >> pin) & 1;
}

/* PCAL::writePin() */
static esp_err_t pcal_write_pin(pcal_t *self, uint8_t reg, uint8_t val) {
  uint8_t data[2] = {reg, val};
  while (i2c_master_transmit(self->m_devHandle, data, sizeof(data), 50) !=
         ESP_OK) {
    ESP_LOGI(TAG, "Waiting on I2C bus...");
    vTaskDelay(pdMS_TO_TICKS(300));
  }

  return ESP_OK;
}

/* PCAL::readPin() */
static uint8_t pcal_read_pin(pcal_t *self, uint8_t reg) {
  uint8_t val = 0;
  while (i2c_master_transmit_receive(self->m_devHandle, &reg, 1, &val, 1, 50) !=
         ESP_OK) {
    ESP_LOGI(TAG, "Waiting on I2C bus...");
    vTaskDelay(pdMS_TO_TICKS(300));
  }

  return val;
}
