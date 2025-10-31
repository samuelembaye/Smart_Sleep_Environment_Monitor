#ifndef LWM2M_CLIENT_H
#define LWM2M_CLIENT_H

#define LWM2M_SERVER_ADDR "172.20.10.3"   /* set to your Windows Wi-Fi IPv4 */
#define LWM2M_SERVER_PORT 5683
#define LWM2M_ENDPOINT_NAME "SSEM-ESP32"


int lwm2m_client_init(void);
int lwm2m_client_start(void);
void lwm2m_update_temperature(float temp);
void lwm2m_update_humidity(float humidity);

#endif
