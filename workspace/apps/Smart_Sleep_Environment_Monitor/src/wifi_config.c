#include "wifi_config.h"
#include <zephyr/kernel.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_mgmt.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/net/dhcpv4.h>
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_REGISTER(wifi_config, LOG_LEVEL_INF);

/* Event callbacks */
static struct net_mgmt_event_callback wifi_cb;
static struct net_mgmt_event_callback ipv4_cb;

/* Gates */
static K_SEM_DEFINE(sem_wifi_assoc, 0, 1);
static K_SEM_DEFINE(sem_ipv4_addr, 0, 1);

/* Optional UART mirror */
static struct my_uart_config *g_uart = NULL;
static inline void uart_note(const char *s) { if (g_uart) { uart_send(g_uart->dev, s); } }

/* Small helper to print current Wi-Fi status */
static void print_wifi_iface_status(struct net_if *iface)
{
    struct wifi_iface_status st;
    if (net_mgmt(NET_REQUEST_WIFI_IFACE_STATUS, iface, &st, sizeof(st)) == 0) {
        LOG_INF("STA: state=%d ssid=%s chan=%u rssi=%d", st.state, st.ssid, st.channel, st.rssi);
        if (g_uart) {
            char buf[128];
            snprintk(buf, sizeof(buf), "ℹ️ Wi-Fi: state=%d ssid=%s chan=%u rssi=%d\r\n",
                     st.state, st.ssid, st.channel, st.rssi);
            uart_note(buf);
        }
    } else {
        LOG_WRN("STA_STATUS query failed");
    }
}

/* Wi-Fi connect/disconnect results */
static void on_wifi_event(struct net_mgmt_event_callback *cb,
                          uint64_t  mgmt_event, struct net_if *iface)
{
    ARG_UNUSED(iface);

#ifdef CONFIG_NET_MGMT_EVENT_INFO
    const struct wifi_status *st = (const struct wifi_status *)cb->info;
#else
    const struct wifi_status *st = NULL;
#endif

    if (mgmt_event == NET_EVENT_WIFI_CONNECT_RESULT) {
        if (st && st->status) {
            LOG_ERR("Wi-Fi connect failed, status=%d", st->status);
            uart_note("❌ Wi-Fi connect failed\r\n");
            k_sem_give(&sem_wifi_assoc); /* unblock waiter to allow retry */
        } else {
            LOG_INF("Wi-Fi associated");
            uart_note("✅ Wi-Fi associated\r\n");
            k_sem_give(&sem_wifi_assoc);
        }
    } else if (mgmt_event == NET_EVENT_WIFI_DISCONNECT_RESULT) {
        if (st && st->status) {
            LOG_WRN("Wi-Fi disconnect req failed, status=%d", st->status);
        } else {
            LOG_WRN("Wi-Fi disconnected");
            uart_note("⚠️ Wi-Fi disconnected\r\n");
        }
    }
}

/* IPv4 address acquisition (fires for DHCP or static) */
static void on_ipv4_event(struct net_mgmt_event_callback *cb,
                          uint64_t  mgmt_event, struct net_if *iface)
{
    if (mgmt_event == NET_EVENT_IPV4_ADDR_ADD) {
        LOG_INF("IPv4 address added");
        /* Print IP */
        struct in_addr *addr = net_if_ipv4_get_global_addr(iface, NET_ADDR_PREFERRED);
        if (addr) {
            char ip[NET_IPV4_ADDR_LEN];
            net_addr_ntop(AF_INET, addr, ip, sizeof(ip));
            char buf[64];
            snprintk(buf, sizeof(buf), "🟢 IP: %s\r\n", ip);
            uart_note(buf);
        }
        k_sem_give(&sem_ipv4_addr);
    }
}

int wifi_connect(struct my_uart_config *uart_cfg)
{
    g_uart = uart_cfg;

    struct net_if *iface = net_if_get_first_wifi();
    if (!iface) {
        LOG_ERR("No Wi-Fi interface found");
        uart_note("❌ No Wi-Fi interface found\r\n");
        return -ENODEV;
    }

    /* Bring iface up explicitly */
    net_if_up(iface);

    /* Subscribe to events */
    net_mgmt_init_event_callback(&wifi_cb, on_wifi_event,
        NET_EVENT_WIFI_CONNECT_RESULT |
        NET_EVENT_WIFI_DISCONNECT_RESULT);
    net_mgmt_add_event_callback(&wifi_cb);

    net_mgmt_init_event_callback(&ipv4_cb, on_ipv4_event,
        NET_EVENT_IPV4_ADDR_ADD);
    net_mgmt_add_event_callback(&ipv4_cb);

    /* Connection parameters */
    struct wifi_connect_req_params params = {
        .ssid = WIFI_SSID,
        .ssid_length = strlen(WIFI_SSID),
        .psk = WIFI_PASSWORD,
        .psk_length = strlen(WIFI_PASSWORD),
        .channel = WIFI_CHANNEL_ANY,
        .security = WIFI_SECURITY_TYPE_PSK, /* WPA2-PSK */
        .band = WIFI_FREQ_BAND_UNKNOWN,
        .mfp = WIFI_MFP_OPTIONAL,
    };

    /* Try up to 3 times (hotspots can be flaky) */
    for (int attempt = 1; attempt <= 3; ++attempt) {
        char buf[96];
        snprintk(buf, sizeof(buf), "🛜 Connecting to SSID: %s (try %d/3)\r\n", WIFI_SSID, attempt);
        uart_note(buf);
        LOG_INF("Connecting to SSID: %s (attempt %d)", WIFI_SSID, attempt);

        /* Clear semaphores */
        while (k_sem_count_get(&sem_wifi_assoc)) k_sem_take(&sem_wifi_assoc, K_NO_WAIT);
        while (k_sem_count_get(&sem_ipv4_addr)) k_sem_take(&sem_ipv4_addr, K_NO_WAIT);

        int ret = net_mgmt(NET_REQUEST_WIFI_CONNECT, iface, &params, sizeof(params));
        if (ret) {
            LOG_ERR("NET_REQUEST_WIFI_CONNECT failed (%d)", ret);
            uart_note("❌ connect request failed\r\n");
            k_sleep(K_SECONDS(2));
            continue;
        }

        /* Wait for association: event or poll fallback */
        bool associated = false;

        if (k_sem_take(&sem_wifi_assoc, K_SECONDS(20)) == 0) {
            associated = true;
        } else {
            for (int i = 0; i < 20; ++i) { /* ~10 s */
                struct wifi_iface_status st;
                if (net_mgmt(NET_REQUEST_WIFI_IFACE_STATUS, iface, &st, sizeof(st)) == 0) {
                    /* COMPLETED means associated & authenticated; ASSOCIATED also acceptable */
                    if (st.state >= WIFI_STATE_ASSOCIATED) {
                        associated = true;
                        uart_note("✅ (poll) Wi-Fi associated\r\n");
                        break;
                    }
                }
                k_msleep(500);
            }
        }
        print_wifi_iface_status(iface);

        if (!associated) {
            uart_note("⏳ Assoc timeout; retrying\r\n");
            LOG_ERR("Association timeout");
            continue;
        }

#if defined(CONFIG_NET_DHCPV4)
        /* If AUTO_DHCP is enabled this is harmless; otherwise it kicks DHCP */
        net_dhcpv4_start(iface);
#endif

        /* Wait for IP: event or poll fallback */
        bool got_ip = false;
        if (k_sem_take(&sem_ipv4_addr, K_SECONDS(20)) == 0) {
            got_ip = true;
        } else {
            for (int i = 0; i < 20; ++i) { /* ~10 s */
                if (net_if_ipv4_get_global_addr(iface, NET_ADDR_PREFERRED)) {
                    got_ip = true;
                    break;
                }
                k_msleep(500);
            }
        }

        if (!got_ip) {
            uart_note("⏳ IPv4 timeout; retrying\r\n");
            LOG_ERR("IPv4 address acquisition timeout");
            continue;
        }

        uart_note("🟢 Wi-Fi ready with IP\r\n");
        LOG_INF("Wi-Fi ready with IP");
        return 0;
    }

    uart_note("❌ Wi-Fi failed after retries\r\n");
    return -ETIMEDOUT;
}
