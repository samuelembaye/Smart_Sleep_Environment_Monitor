#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

#include "uart_driver.h"  // Include for struct my_uart_config

/* WiFi Configuration - UPDATE THESE FOR YOUR NETWORK */
#define WIFI_SSID "Sam"
#define WIFI_PASSWORD "123456qwert"

/* WiFi functions - now accepts UART config for debugging */
int wifi_connect(struct my_uart_config *uart_cfg);

#endif /* WIFI_CONFIG_H */