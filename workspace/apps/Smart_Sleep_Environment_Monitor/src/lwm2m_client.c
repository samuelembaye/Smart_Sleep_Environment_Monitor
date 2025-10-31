#include "lwm2m_client.h"
#include <zephyr/logging/log.h>
#include <zephyr/kernel.h>
#include <zephyr/net/lwm2m.h>
#include <stdio.h>

LOG_MODULE_REGISTER(lwm2m_client, LOG_LEVEL_INF);

static struct lwm2m_ctx client_ctx;

static void rd_client_event_cb(struct lwm2m_ctx *ctx,
                               enum lwm2m_rd_client_event event)
{
    switch (event) {
    case LWM2M_RD_CLIENT_EVENT_REGISTRATION_COMPLETE:
        LOG_INF("LwM2M: registration complete");
        break;
    case LWM2M_RD_CLIENT_EVENT_REGISTRATION_FAILURE:
        LOG_ERR("LwM2M: registration failure");
        break;
    case LWM2M_RD_CLIENT_EVENT_DEREGISTER_FAILURE:
        LOG_ERR("LwM2M: deregister failure");
        break;
    default:
        LOG_INF("LwM2M: event %d", event);
        break;
    }
}

int lwm2m_client_init(void)
{
    LOG_INF("LwM2M client init: %s -> %s:%d",
            LWM2M_ENDPOINT_NAME, LWM2M_SERVER_ADDR, LWM2M_SERVER_PORT);
    return 0;
}

int lwm2m_client_start(void)
{
    /* Zephyr 3.7: 5-argument API */
    int ret = lwm2m_rd_client_start(&client_ctx,
                                    LWM2M_ENDPOINT_NAME,
                                    0,  // flags
                                    rd_client_event_cb,
                                    NULL);
    if (ret < 0) {
        LOG_ERR("LwM2M start failed: %d", ret);
        return ret;
    }

    LOG_INF("LwM2M client started");
    return 0;
}

void lwm2m_update_temperature(float temp) { ARG_UNUSED(temp); }
void lwm2m_update_humidity(float rh)      { ARG_UNUSED(rh); }