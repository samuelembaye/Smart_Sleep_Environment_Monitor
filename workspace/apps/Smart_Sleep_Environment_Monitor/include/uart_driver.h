#ifndef UART_DRIVER_H
#define UART_DRIVER_H

#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>

struct my_uart_config {
    const struct device *dev; // Zephyr device (e.g., uart1)
};

int uart_init(struct my_uart_config *cfg);              // open & check device
int uart_send(const struct device *dev, const char *s); // blocking print
int uart_receive(const struct device *dev, char *c, uint32_t timeout_ms);

#endif
