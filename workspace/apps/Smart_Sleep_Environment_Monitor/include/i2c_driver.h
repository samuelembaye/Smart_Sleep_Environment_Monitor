// i2c_driver.h -- Zephyr port
#ifndef I2C_DRIVER_H
#define I2C_DRIVER_H

#include <zephyr/device.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>

typedef enum {
    HTU21_TEMPERATURE,
    HTU21_HUMIDITY
} weather;

int i2c_master_simple_init(const struct device **i2c_dev);
int i2c_write_wrapper(const struct device *dev, uint8_t addr, const uint8_t *data, size_t len);
int i2c_read_wrapper(const struct device *dev, uint8_t addr, uint8_t *buffer, size_t len);
int i2c_read_weather_htu21(const struct device *dev, weather weather_type, float *result);

#endif