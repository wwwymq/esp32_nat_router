set(main_priv_requires
    esp_wifi esp_netif console nvs_flash driver esp_http_server
    fatfs cmd_router dhcpserver wpa_supplicant cmd_system acl remote_console
    syslog json esp_wireguard esp_eth http_server mqtt_ha app_update
    esp_partition)

set(main_srcs
    "esp32_nat_router.c"
    "portmap.c"
    "dhcp_manager.c"
    "vpn_manager.c"
    "netif_hooks.c")

if(CONFIG_USB_LAN_ENABLE)
    list(APPEND main_srcs "usb_lan.c")
    list(APPEND main_priv_requires esp_tinyusb)
endif()

idf_component_register(SRCS ${main_srcs}
                            INCLUDE_DIRS "."
                    PRIV_REQUIRES ${main_priv_requires})
target_compile_options(__idf_main PRIVATE -O2)
# Setup and event-handling files build for size; netif_hooks.c stays on -O2
# because it sits on the packet path. Source-level COMPILE_OPTIONS are emitted
# after the target options, so the later -Os wins for the listed files.
set_source_files_properties(esp32_nat_router.c portmap.c dhcp_manager.c vpn_manager.c
    PROPERTIES COMPILE_OPTIONS "-Os")
