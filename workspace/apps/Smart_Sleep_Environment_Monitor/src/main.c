#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_ip.h>

#include "i2c_driver.h"
#include "uart_driver.h"
#include "wifi_config.h"
#include "lwm2m_client.h"

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

/* Optional: helper to print current IPv4 */
static void print_current_ip(struct my_uart_config *ucfg)
{
    struct net_if *iface = net_if_get_default();
    if (!iface) return;

    struct in_addr *addr = net_if_ipv4_get_global_addr(iface, NET_ADDR_PREFERRED);
    if (addr) {
        char ip_str[NET_IPV4_ADDR_LEN];
        net_addr_ntop(AF_INET, addr, ip_str, sizeof(ip_str));
        char buf[64];
        snprintk(buf, sizeof(buf), " IP: %s\r\n", ip_str);
        uart_send(ucfg->dev, buf);
        LOG_INF("IPv4 address: %s", ip_str);
    }
}

int main(void)
{
    const struct device *i2c_dev = NULL;
    struct my_uart_config ucfg;
    float t = 0.0f, h = 0.0f;
    char json_buf[128];

    /* UART first */
    if (uart_init(&ucfg)) {
        return -1;
    }
    uart_send(ucfg.dev, "📝 === MAIN STARTED ===\r\n");

    /* I2C + sensor init */
    if (i2c_master_simple_init(&i2c_dev)) {
        uart_send(ucfg.dev, " I2C init failed\r\n");
        LOG_ERR("I2C init failed");
        return -1;
    }
    uart_send(ucfg.dev, "📝 === I2C OK ===\r\n");

    /* Wi-Fi connect (blocking until IP with retries + fallbacks) */
    uart_send(ucfg.dev, "📝 === BEFORE WIFI INIT ===\r\n");
    if (wifi_connect(&ucfg) != 0) {
        uart_send(ucfg.dev, " Wi-Fi failed after retries\r\n");
        LOG_ERR("Wi-Fi failed");
        /* Continue without network if you prefer; we continue */
    } else {
        uart_send(ucfg.dev, " Wi-Fi ready\r\n");
        print_current_ip(&ucfg);

        /* LwM2M start */
        uart_send(ucfg.dev, "📝 Initializing LwM2M client...\r\n");
        if (lwm2m_client_init() == 0) {
            if (lwm2m_client_start() == 0) {
                uart_send(ucfg.dev, " LwM2M client started\r\n");
            } else {
                uart_send(ucfg.dev, " LwM2M start returned error\r\n");
            }
        } else {
            uart_send(ucfg.dev, " LwM2M init failed\r\n");
        }
    }

    uart_send(ucfg.dev, "📝 === APPLICATION RUNNING ===\r\n");

    /* Main loop: read HTU21, print JSON over UART, push to LwM2M */
    while (1) {
        int terr = i2c_read_weather_htu21(i2c_dev, HTU21_TEMPERATURE, &t);
        int herr = i2c_read_weather_htu21(i2c_dev, HTU21_HUMIDITY, &h);

        if (!terr && !herr) {
            snprintk(json_buf, sizeof(json_buf),
                     "{\"sensor_id\":1,\"temperature\":%.2f,\"humidity\":%.2f}\r\n",
                     (double)t, (double)h);
            uart_send(ucfg.dev, json_buf);

            /* Update IPSO objects via your LwM2M helpers */
            lwm2m_update_temperature(t);
            lwm2m_update_humidity(h);
        } else {
            uart_send(ucfg.dev, " Sensor read failed\r\n");
        }

        k_msleep(1000);
    }

    /* Not reached */
    // return 0;
}
