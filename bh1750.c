#include "bh1750.h"
#include "pico/stdlib.h"

void bh1750_init(i2c_inst_t *i2c) {
    uint8_t cmd = 0x10; // Continuous H-Resolution Mode
    i2c_write_blocking(i2c, BH1750_ADDR, &cmd, 1, false);
    sleep_ms(180);
}

float bh1750_read_lux(i2c_inst_t *i2c) {
    uint8_t buffer[2];
    i2c_read_blocking(i2c, BH1750_ADDR, buffer, 2, false);

    uint16_t raw = (buffer[0] << 8) | buffer[1];
    return raw / 1.2f;
}
