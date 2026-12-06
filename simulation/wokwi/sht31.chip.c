// SHT31 temperature/humidity sensor model for Wokwi (I2C address 0x44).
// Answers the real SHT31 commands (status read, single-shot measurement)
// with correct CRC bytes, so the firmware uses the normal Adafruit_SHT31
// library. Click the chip during simulation to move the sliders.

#include "wokwi-api.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  uint32_t temp_attr;
  uint32_t hum_attr;
  uint8_t cmd[2];
  int cmd_len;
  uint8_t out[6];
  int out_len;
  int out_pos;
} chip_state_t;

// CRC-8 used by Sensirion: polynomial 0x31, initial value 0xFF
static uint8_t crc8(const uint8_t *data, int len) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < len; i++) {
    crc ^= data[i];
    for (int b = 0; b < 8; b++) {
      if (crc & 0x80) crc = (crc << 1) ^ 0x31;
      else crc = crc << 1;
    }
  }
  return crc;
}

static void put_word(chip_state_t *chip, int at, uint16_t value) {
  chip->out[at] = value >> 8;
  chip->out[at + 1] = value & 0xFF;
  chip->out[at + 2] = crc8(&chip->out[at], 2);
}

static void handle_command(chip_state_t *chip) {
  uint16_t cmd = (chip->cmd[0] << 8) | chip->cmd[1];
  chip->out_pos = 0;
  if (cmd == 0xF32D) {
    // read status register
    put_word(chip, 0, 0x0000);
    chip->out_len = 3;
  } else if ((cmd >> 8) == 0x24 || (cmd >> 8) == 0x2C) {
    // single-shot measurement
    float t = attr_read_float(chip->temp_attr);
    float h = attr_read_float(chip->hum_attr);
    if (h < 0) h = 0;
    if (h > 100) h = 100;
    uint16_t rawT = (uint16_t)((t + 45.0f) * 65535.0f / 175.0f);
    uint16_t rawH = (uint16_t)(h * 65535.0f / 100.0f);
    put_word(chip, 0, rawT);
    put_word(chip, 3, rawH);
    chip->out_len = 6;
    printf("SHT31: measured %.1f C, %.1f %%RH\n", t, h);
  } else {
    // soft reset, heater, clear status: no data to send
    chip->out_len = 0;
  }
}

static bool on_i2c_connect(void *user_data, uint32_t address, bool read) {
  chip_state_t *chip = user_data;
  if (!read) chip->cmd_len = 0;
  return true;
}

static uint8_t on_i2c_read(void *user_data) {
  chip_state_t *chip = user_data;
  if (chip->out_pos < chip->out_len) return chip->out[chip->out_pos++];
  return 0xFF;
}

static bool on_i2c_write(void *user_data, uint8_t data) {
  chip_state_t *chip = user_data;
  if (chip->cmd_len < 2) chip->cmd[chip->cmd_len++] = data;
  if (chip->cmd_len == 2) handle_command(chip);
  return true;
}

static void on_i2c_disconnect(void *user_data) {
}

void chip_init(void) {
  chip_state_t *chip = malloc(sizeof(chip_state_t));
  memset(chip, 0, sizeof(chip_state_t));
  chip->temp_attr = attr_init_float("temperature", 26.0);
  chip->hum_attr = attr_init_float("humidity", 55.0);

  i2c_config_t i2c;
  memset(&i2c, 0, sizeof(i2c));
  i2c.user_data = chip;
  i2c.address = 0x44;
  i2c.scl = pin_init("SCL", INPUT);
  i2c.sda = pin_init("SDA", INPUT);
  i2c.connect = on_i2c_connect;
  i2c.read = on_i2c_read;
  i2c.write = on_i2c_write;
  i2c.disconnect = on_i2c_disconnect;
  i2c_init(&i2c);

  printf("SHT31 model ready at I2C address 0x44\n");
}
