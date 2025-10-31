#include "uart_driver.h"
#include <zephyr/logging/log.h>
#include <string.h>
#include <zephyr/kernel.h>  // Add this for k_msleep

LOG_MODULE_REGISTER(uart_drv, LOG_LEVEL_INF);

int uart_init(struct my_uart_config *cfg)
{
    // Try to get UART device from devicetree alias or directly
    cfg->dev = DEVICE_DT_GET(DT_NODELABEL(uart1));
    
    if (!device_is_ready(cfg->dev)) {
        // Fallback: try to get by name
        cfg->dev = device_get_binding("UART_1");
        if (!cfg->dev) {
            LOG_ERR("UART1 device not ready or not found");
            return -ENODEV;
        }
    }
    
    LOG_INF("UART device ready");
    return 0;
}

int uart_send(const struct device *dev, const char *s)
{
    for (size_t i = 0; s[i]; ++i) {
        uart_poll_out(dev, s[i]);
    }
    return 0;
}

int uart_receive(const struct device *dev, char *c, uint32_t timeout_ms)
{
    int rc;
    uint32_t waited = 0;
    while ((rc = uart_poll_in(dev, (unsigned char *)c)) != 0) {
        if (waited >= timeout_ms) return 0; // no data
        k_msleep(1);
        waited += 1;
    }
    return 1; // one char read
}