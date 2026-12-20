/* USB Ethernet LAN port for ESP32-S2 using TinyUSB (CDC-NCM).
 *
 * The ESP32-S2 has a single USB OTG port (GPIO19/20). When this feature is
 * enabled the port is used as a USB Ethernet gadget instead of the USB
 * serial console, so the console must run on UART0 (see
 * sdkconfig.defaults.esp32s2).
 *
 * Network layout:
 *   uplink (WiFi STA / ETH)  <--NAT-->  192.168.5.1/24 (this USB LAN)
 *                                         ^
 *                                         +-- PC via USB NIC (DHCP 192.168.5.x)
 *
 * The interface has its own subnet (default 192.168.5.1/24) to avoid two
 * lwIP interfaces sharing one broadcast domain. Clients get an address from
 * the DHCP server, their traffic is NATed to the uplink, and the router's
 * Web UI / console stay reachable at http://192.168.5.1/.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sdkconfig.h"

#if CONFIG_USB_LAN_ENABLE

#include <stdlib.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_mac.h"
#include "lwip/esp_netif_net_stack.h"
#include "lwip/lwip_napt.h"
#include "dhcpserver/dhcpserver.h"
#include "dhcpserver/dhcpserver_options.h"
#include "tinyusb.h"
#include "tinyusb_default_config.h"
#include "tinyusb_net.h"
#include "usb_lan.h"

static const char *TAG = "usb_lan";

static esp_netif_t *s_netif = NULL;
static esp_netif_ip_info_t s_ip_info;

/* Free the RX buffer allocated in usb_lan_rx_cb() once lwIP is done with it. */
static void usb_lan_free_rx(void *h, void *buffer)
{
    free(buffer);
}

/* lwIP -> USB: called from the tcpip thread with a linear Ethernet frame. */
static esp_err_t usb_lan_transmit(void *h, void *buffer, size_t len)
{
    if (s_netif == NULL || buffer == NULL || len == 0 || len > 0xFFFF) {
        return ESP_ERR_INVALID_ARG;
    }
    /* Synchronous send: returns after TinyUSB copied the frame, so the lwIP
     * buffer can be reused right away. 20 ms is plenty for full-speed USB
     * (one 1514-byte frame takes ~1.3 ms on the wire); drop on timeout. */
    esp_err_t err = tinyusb_net_send_sync(buffer, (uint16_t)len, NULL, pdMS_TO_TICKS(20));
    if (err != ESP_OK) {
        return ESP_FAIL;
    }
    return ESP_OK;
}

/* USB -> lwIP: called from the TinyUSB task; the buffer is only valid for the
 * duration of the callback, so copy it before handing it to esp_netif. */
static esp_err_t usb_lan_rx_cb(void *buffer, uint16_t len, void *ctx)
{
    if (s_netif == NULL || buffer == NULL || len == 0) {
        return ESP_OK;
    }
    void *copy = malloc(len);
    if (copy == NULL) {
        return ESP_ERR_NO_MEM;
    }
    memcpy(copy, buffer, len);
    if (esp_netif_receive(s_netif, copy, len, NULL) != ESP_OK) {
        free(copy);
    }
    return ESP_OK;
}

static void usb_lan_tusb_event(tinyusb_event_t *event, void *arg)
{
    switch (event->id) {
        case TINYUSB_EVENT_ATTACHED:
            ESP_LOGI(TAG, "USB host attached");
            break;
        case TINYUSB_EVENT_DETACHED:
            ESP_LOGI(TAG, "USB host detached");
            break;
        default:
            break;
    }
}

esp_err_t usb_lan_init(const char *dns_ip, bool nat_enabled)
{
    if (s_netif != NULL) {
        return ESP_OK;
    }

    /* Derive locally administered MAC addresses from the factory WiFi MAC:
     * one for the USB NIC seen by the host, one for the lwIP interface. */
    uint8_t base_mac[6] = {0};
    if (esp_read_mac(base_mac, ESP_MAC_WIFI_STA) != ESP_OK) {
        ESP_LOGW(TAG, "esp_read_mac failed, using fixed MAC");
        base_mac[0] = 0x02; base_mac[1] = 0x32; base_mac[2] = 0x53;
        base_mac[3] = 0x00; base_mac[4] = 0x00; base_mac[5] = 0x01;
    }
    uint8_t usb_mac[6];
    memcpy(usb_mac, base_mac, sizeof(usb_mac));
    usb_mac[0] = (uint8_t)((usb_mac[0] | 0x02) & 0xFE);   /* locally administered, unicast */
    uint8_t netif_mac[6];
    memcpy(netif_mac, usb_mac, sizeof(netif_mac));
    netif_mac[5] ^= 0x01;

    /* Static IPv4 configuration of the USB LAN segment. */
    s_ip_info.ip.addr = esp_ip4addr_aton(CONFIG_USB_LAN_IP);
    s_ip_info.gw.addr = s_ip_info.ip.addr;
    s_ip_info.netmask.addr = esp_ip4addr_aton(CONFIG_USB_LAN_NETMASK);

    esp_netif_inherent_config_t base_cfg = {
        .flags = ESP_NETIF_DHCP_SERVER | ESP_NETIF_FLAG_AUTOUP,
        .ip_info = &s_ip_info,
        .if_key = "USB_LAN",
        .if_desc = "usb ethernet lan",
        /* Lower than AP (10), ETH (50) and STA (100) so it never becomes the
         * default interface (uplink). */
        .route_prio = 5,
    };
    esp_netif_driver_ifconfig_t driver_cfg = {
        .handle = (void *)1,  /* TinyUSB net is a static singleton, must be != NULL */
        .transmit = usb_lan_transmit,
        .driver_free_rx_buffer = usb_lan_free_rx,
    };
    struct esp_netif_netstack_config lwip_cfg = {
        .lwip = {
            .init_fn = ethernetif_init,
            .input_fn = ethernetif_input,
        }
    };
    esp_netif_config_t cfg = {
        .base = &base_cfg,
        .driver = &driver_cfg,
        .stack = &lwip_cfg,
    };

    s_netif = esp_netif_new(&cfg);
    if (s_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create USB LAN netif");
        return ESP_FAIL;
    }
    esp_netif_set_mac(s_netif, netif_mac);

    /* DHCP server: hand out a DNS server to clients. */
    dhcps_offer_t dhcps_dns_value = OFFER_DNS;
    esp_netif_dhcps_option(s_netif, ESP_NETIF_OP_SET, ESP_NETIF_DOMAIN_NAME_SERVER,
                           &dhcps_dns_value, sizeof(dhcps_dns_value));
    usb_lan_set_dns(dns_ip);

    /* Install the TinyUSB driver first: the TinyUSB task resets the string
     * descriptor table (tinyusb_descriptors_set) when it starts, so the MAC
     * string registered by tinyusb_net_init() must be set afterwards. */
    tinyusb_config_t tusb_cfg = TINYUSB_DEFAULT_CONFIG(usb_lan_tusb_event);
    esp_err_t err = tinyusb_driver_install(&tusb_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "tinyusb_driver_install failed: %s", esp_err_to_name(err));
        esp_netif_destroy(s_netif);
        s_netif = NULL;
        return err;
    }

    /* Network class init: registers callbacks and the MAC string descriptor. */
    tinyusb_net_config_t net_cfg = {
        .on_recv_callback = usb_lan_rx_cb,
        .free_tx_buffer = NULL,
        .on_init_callback = NULL,
        .user_context = NULL,
    };
    memcpy(net_cfg.mac_addr, usb_mac, sizeof(net_cfg.mac_addr));
    err = tinyusb_net_init(&net_cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "tinyusb_net_init failed: %s", esp_err_to_name(err));
        esp_netif_destroy(s_netif);
        s_netif = NULL;
        return err;
    }

    /* Bring the interface up: sets the IP and starts the DHCP server. */
    esp_netif_action_start(s_netif, NULL, 0, NULL);

    if (nat_enabled) {
        ip_napt_enable(s_ip_info.ip.addr, 1);
    }

    ESP_LOGI(TAG, "USB LAN ready at " IPSTR "/24 (DHCP server%s)",
             IP2STR(&s_ip_info.ip), nat_enabled ? ", NAT on" : ", NAT off");
    return ESP_OK;
}

bool usb_lan_is_ready(void)
{
    return s_netif != NULL;
}

bool usb_lan_is_local_ip(uint32_t ip_addr)
{
    return s_netif != NULL && ip_addr != 0 && ip_addr == s_ip_info.ip.addr;
}

void usb_lan_set_dns(const char *dns_ip)
{
    if (s_netif == NULL) {
        return;
    }
    const char *dns_src = (dns_ip != NULL && dns_ip[0] != '\0') ? dns_ip : "1.1.1.1";
    esp_netif_dns_info_t dnsserver = {0};
    dnsserver.ip.u_addr.ip4.addr = esp_ip4addr_aton(dns_src);
    dnsserver.ip.type = ESP_IPADDR_TYPE_V4;
    esp_netif_set_dns_info(s_netif, ESP_NETIF_DNS_MAIN, &dnsserver);
}

#endif /* CONFIG_USB_LAN_ENABLE */
