#include "i2c_driver.h"
#include <zephyr/logging/log.h>
LOG_MODULE_REGISTER(i2c_drv, LOG_LEVEL_INF);

#define HTU21_ADDR           0x40
#define CMD_READ_TEMP        0xE3
#define CMD_READ_HUMIDITY    0xE5

int i2c_master_simple_init(const struct device **i2c_dev)
{
    const struct device *dev = DEVICE_DT_GET(DT_NODELABEL(i2c0));
    if (!device_is_ready(dev)) {
        LOG_ERR("I2C0 not ready");
        return -ENODEV;
    }
    *i2c_dev = dev;
    return 0;
}

int i2c_write_wrapper(const struct device *dev, uint8_t addr, const uint8_t *data, size_t len)
{
    int ret = i2c_write(dev, data, len, addr);
    return ret;
}

int i2c_read_wrapper(const struct device *dev, uint8_t addr, uint8_t *buffer, size_t len)
{
    return i2c_read(dev, buffer, len, addr);
}

int i2c_read_weather_htu21(const struct device *dev, weather type, float *out)
{
    uint8_t cmd = (type == HTU21_TEMPERATURE) ? CMD_READ_TEMP : CMD_READ_HUMIDITY;
    uint8_t data[3] = {0};
    int ret = i2c_write_read(dev, HTU21_ADDR, &cmd, 1, data, 3);
    if (ret) return ret;

    uint16_t raw = ((uint16_t)data[0] << 8) | (data[1] & 0xFC);
    if (type == HTU21_TEMPERATURE) *out = -46.85f + (175.72f * raw / 65536.0f);
    else                           *out =  -6.00f + (125.00f * raw / 65536.0f);
    return 0;
}