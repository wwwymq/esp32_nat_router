/* USB Ethernet LAN port (TinyUSB CDC-NCM gadget).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize the USB Ethernet LAN interface.
 *
 * The USB OTG port enumerates as a USB network adapter (CDC-NCM, supported
 * natively by Linux, Windows 10+ and macOS). It is exposed as a downstream
 * LAN interface with its own IPv4 subnet (CONFIG_USB_LAN_IP, default
 * 192.168.5.1/24), a DHCP server and (when nat_enabled is true) NAPT to the
 * uplink interface.
 *
 * @param dns_ip      DNS server address offered to DHCP clients (NULL or ""
 *                    falls back to 1.1.1.1)
 * @param nat_enabled enable NAPT on the USB LAN interface
 *
 * @return ESP_OK on success, error code otherwise.
 */
esp_err_t usb_lan_init(const char *dns_ip, bool nat_enabled);

/**
 * Update the DNS server offered to USB LAN DHCP clients.
 *
 * @param dns_ip DNS server address (NULL or "" falls back to 1.1.1.1)
 */
void usb_lan_set_dns(const char *dns_ip);

/**
 * @return true once the USB LAN interface has been initialized.
 */
bool usb_lan_is_ready(void);

/**
 * Check whether an address (network byte order) is this interface's IP.
 * Used by the web server / SSH console to treat connections arriving on the
 * USB LAN port as local management access (same policy as the AP interface).
 */
bool usb_lan_is_local_ip(uint32_t ip_addr);

#ifdef __cplusplus
}
#endif
