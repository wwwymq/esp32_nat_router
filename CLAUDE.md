# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

ESP-IDF (5.5.x) firmware that turns an ESP32 into a WiFi NAT router: AP interface downstream, WiFi STA or Ethernet (LAN8720) upstream, optional WireGuard uplink. Configured via web UI, serial console, remote TCP console, and an MCP bridge. User docs live in the GitHub wiki; a local copy is in `wiki/` (untracked here, published separately).

This tree is a customized build for the **ESP32-C3 (SuperMini)** and **ESP32-S2 (USB LAN)** targets: the Web UI is in Chinese and responsive, the C3 target is trimmed to fit its small RAM/flash budget, and the S2 target adds a TinyUSB CDC-NCM USB Ethernet LAN port (see "ESP32-C3 customizations" and "ESP32-S2 USB LAN" below).

## Build

ESP-IDF environment must be sourced first (`. $IDF_PATH/export.sh`).

```bash
idf.py build                       # default target from ./sdkconfig
idf.py flash monitor

# Single variant, same layout the release script uses:
idf.py -B build_eth -D SDKCONFIG=sdkconfig.eth \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.eth_common;sdkconfig.defaults.wt32_eth01" build

./build_all_targets.sh             # all 8 variants, clean builds, copies to firmware_*/
```

- Variants: `esp32`, `esp32s2`, `esp32s3`, `esp32c3`, `esp32c5`, `esp32c6` (WiFi uplink) and `wt32_eth01`, `esp32_poe_iso` (Ethernet uplink, chip esp32). Each has its own `build_<x>/` dir and `sdkconfig.<x>` file; the mapping is in `build_all_targets.sh`.
- `sdkconfig*` (except `sdkconfig.defaults*`) and `build*/` are gitignored — change defaults in `sdkconfig.defaults*`, not in generated sdkconfig files.
- No test suite; verification is building the affected targets and testing on hardware.
- **Flash budget:** the app must fit `ota_0` (1536 KiB, `partitions_example.csv`). C3/C5 are close to the limit; the build script warns above 95%. Check `idf.py size-components` when adding code.

## Releases

- Version is `PROJECT_VER` in the top-level `CMakeLists.txt`; also bump `version` in `manifest_*.json` (web installer).
- `firmware_*/` hold committed release binaries produced by `build_all_targets.sh`. Don't touch them in normal code commits; they're regenerated in separate "firmware build" commits.

## Architecture

- `main/esp32_nat_router.c` — `app_main`, NVS/console init, WiFi/ETH init and event handlers, STA reconnect logic, LED status thread, antenna switch.
- `main/netif_hooks.c` — **the packet hot path.** Wraps lwIP `netif->input`/`linkoutput` of the uplink and AP netifs for byte counting, per-client stats, ACL, TTL rewrite, MSS clamping, Path MTU (ICMP Frag Needed), VPN kill switch. Keep it fast: `IRAM_ATTR`, no logging/allocation per packet, compiled `-O2` while the rest of `main` is `-Os` (see `main/CMakeLists.txt`).
- `main/portmap.c`, `dhcp_manager.c` (DHCP reservations), `vpn_manager.c` (WireGuard via the `esp_wireguard` managed component). The WS2812 LED strip support (`led_strip_status.c`) has been removed; only the single GPIO status LED remains.
- `main/usb_lan.c` (+ `include/usb_lan.h`) — **ESP32-S2 only** (`CONFIG_USB_LAN_ENABLE`): TinyUSB CDC-NCM USB Ethernet gadget exposed as a downstream lwIP netif (`USB_LAN`, default 192.168.5.1/24, DHCP server, NAPT). Uses the `espressif/esp_tinyusb` 3.0.1 managed component, pulled in only when `target == esp32s2` (see `main/idf_component.yml`).
- `components/`:
  - `cmd_router` — almost all console commands, plus the NVS accessors `get/set_config_param_{str,int,blob}` (declared in `include/wifi_config.h`).
  - `cmd_system` — system commands (heap, tasks, restart, …).
  - `http_server` — web UI. Pages are C string macros in `pages/page_*.h`, streamed in chunks; shared responsive CSS is in `pages/page_common.h` (`PAGE_COMMON_CSS` for plain templates, `PAGE_COMMON_CSS_FMT` for printf-style templates like `SCAN_PAGE` where `%` must be doubled). Handlers and `/api/*` endpoints (config export/import, VPN import, OTA upload) in `http_server.c`.
  - `acl` (firewall), `remote_console` (CLI over SSH, default port 22; own minimal SSH server in `ssh_transport.c` built on mbedTLS), `dhcpserver` (patched copy of the lwIP/IDF DHCP server), `mqtt_ha` (compiled out by default on C3), `syslog`.
  - Removed from this tree: `pcap_capture` (packet capture, TCP 19000) and `oled_display` (I2C OLED), along with the `pcap`, `set_oled*` and `set_led_strip` console commands.
- `include/` — shared headers across main and components (`router_config.h` has global tuning vars and `AP_MAX_CONNECTIONS`, which is 5 on C3/C5 and 8 elsewhere).
- `esp_nat_bridge.py` — MCP server (fastmcp + asyncssh) that drives the router through the remote console (one SSH exec per command) and **parses console output with regexes**. If you change the text of a console command's output, update the bridge too.

### Build-time configuration
- `CONFIG_ETH_UPLINK` vs `CONFIG_WIFI_STA_UPLINK` (Kconfig `main/Kconfig.projbuild`) selects the uplink; code uses `#if CONFIG_ETH_UPLINK` with `ethNetif` vs `wifiSTA`. Changes to uplink handling must compile in both modes.
- Per-chip differences use `CONFIG_IDF_TARGET_*` (e.g. 5 GHz band selection only on C5).

### ESP32-C3 customizations
- **Trimmed config** (`sdkconfig.defaults.esp32c3`): MQTT Home Assistant and WPA2-Enterprise (`CONFIG_ESP_WIFI_ENTERPRISE_SUPPORT`) disabled; WiFi buffers reduced (static RX 6, dynamic RX/TX 24/24, MGMT SBUF 16, TX BA WIN 16), `LWIP_DHCPS_MAX_STATION_NUM=8`; default log level WARN with `CONFIG_LOG_MAXIMUM_LEVEL_INFO=y` so `log_level info` still works at runtime; lwIP IPv6 and mDNS queries disabled; mDNS and WS2812 components removed.
- Result: firmware ~1.11 MB (OTA slot 1.5 MB, ~30% headroom) and ~125 KB free heap after boot.
- **Web UI**: all 7 pages are localized to Chinese and responsive. Keep the shared helpers: page headers use `.page-header`/`.page-title`, forms use `<table class='form-table'>` (stacked at ≤640 px), data tables are wrapped in `<div class='table-wrap'>` for horizontal scrolling, and every page must include `PAGE_COMMON_CSS` (or `PAGE_COMMON_CSS_FMT` inside printf templates) before `</style>`.
- **STA connect**: on every target (including C3) the STA does a directed scan for the configured SSID and pins the strongest BSSID/channel, falling back to a normal connect (and clearing `bssid_set`) if the scan finds nothing. Scan results in the Web `/scan` page and the `scan` console command are sorted by RSSI descending.
- **Power**: the SuperMini board's blue LED is on GPIO8, active-low (`set_led_gpio 8`, `set_led_lowactive true`). Brownout resets on this board are almost always caused by an under-powered USB hub, not firmware.

### ESP32-S2 USB LAN

- **USB gadget** (`sdkconfig.defaults.esp32s2`): `CONFIG_TINYUSB_NET_MODE_NCM=y`, `CONFIG_TINYUSB_CDC_ENABLED` off, NCM NTB buffers shrunk to 2×2048 bytes per direction (default 3×3200) because S2 has only 320 KB SRAM and the static buffers overflow DIRAM at link time otherwise. Console moves to UART0 (`CONFIG_ESP_CONSOLE_UART_DEFAULT=y`, GPIO43/44 115200) since the USB OTG port is taken by the NIC.
- **Netif**: custom esp_netif (`if_key="USB_LAN"`, `route_prio=5` so it never becomes the default uplink) built on `ethernetif_init`/`ethernetif_input`; `usb_lan_init()` creates it, sets MAC/DHCP DNS, installs the TinyUSB driver **before** `tinyusb_net_init()` (the TinyUSB task calls `tinyusb_descriptors_set()` on start and would otherwise overwrite the MAC string registered by `tinyusb_net_init()`, making Linux `cdc_ncm` fail with "failed to get mac address"), calls `esp_netif_action_start()` and enables `ip_napt_enable(usb_ip, 1)` when NAT is on. lwIP NAPT is per *input* netif, so enabling it on the USB netif's own IP is what NATs USB clients to the uplink; it can coexist with the AP netif's NAPT.
- **Runtime**: RX callback copies into a malloc'd buffer and calls `esp_netif_receive()`; TX uses `tinyusb_net_send_sync()` with a 20 ms timeout. DNS is re-synced from the AP DNS setting on STA/ETH GOT_IP via `usb_lan_set_dns()`.
- **Access control**: the web server (`http_open_fn` in `http_server.c`) and SSH remote console reject connections whose local IP is not AP/STA/VPN. `usb_lan_is_local_ip()` is checked in both places and follows the `RC_BIND_AP` policy, so the USB LAN port is a local management interface like the AP.
- **Status LED**: Kconfig `LED_GPIO_DEFAULT` / `LED_LOWACTIVE_DEFAULT` (code falls back to -1/0 when an old sdkconfig lacks the symbols). `sdkconfig.defaults.esp32s2` sets GPIO15 low-active; NVS `led_gpio` / `led_low` still override at runtime.
- **OTA**: the web upload endpoint `/api/ota-upload` also works over the AP (`192.168.4.1`) or USB LAN (`192.168.5.1`) with a plain `curl --data-binary @firmware.bin` (no Origin header passes the CSRF check; no login needed when no web password is set).
- **esp_tinyusb 3.0.1 caveat**: only the **NCM** path is complete. ECM/RNDIS mode in 3.0.1 is broken (default USB descriptors omit the network interface, `tinyusb_net.c` is only compiled for NCM, and the MAC string ID is NCM-only) — do not switch `CONFIG_TINYUSB_NET_MODE_*` back to ECM/RNDIS without upgrading/patching the component.
- **Memory / PSRAM**: the board is an ESP32-S2FNR2 (4 MB flash + 2 MB quad PSRAM). `sdkconfig.defaults.esp32s2` enables PSRAM with `SPIRAM_USE_MALLOC=y`, `SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y` (WiFi/lwIP dynamic buffers go to PSRAM first), `SPIRAM_MALLOC_ALWAYSINTERNAL=4096` (plain `malloc` > 4 KB uses PSRAM), `SPIRAM_MALLOC_RESERVE_INTERNAL=32768` and `SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY=y`. The large static Web buffers (`section`/`danger` in `http_server.c`) carry `EXT_RAM_BSS_ATTR` so they live in `.ext_ram.bss` in PSRAM (the macro expands to nothing on targets without PSRAM); scan result buffers use `heap_caps_malloc(..., MALLOC_CAP_SPIRAM)` with a `malloc` fallback. Result: DIRAM static usage drops from ~97.6% to ~84.7%, status page shows internal/PSRAM free memory. Note: enabling PSRAM changes the WiFi Kconfig defaults (`RX_BA_WIN` becomes 16), so `CONFIG_ESP_WIFI_RX_BA_WIN=6` is pinned to match `STATIC_RX_BUFFER_NUM=6`. Check `idf.py size` after adding static buffers.

### Configuration storage
- All settings live in NVS namespace `esp32_nat` (`PARAM_NAMESPACE`). Keys are ≤15 chars.
- A new setting usually needs: NVS key + console command in `cmd_router.c` + web UI field + `wiki/NVS-Storage.md` and `wiki/CLI-Reference.md` entries (and the MCP bridge if it should be exposed there).
- Config export (`nvs_export_to_json_robust` in `http_server.c`) dumps every key; secrets are excluded from plaintext exports by an explicit list — add any new credential key there.

## Conventions and gotchas

- RAM is the tightest resource. Features are off by default and must allocate nothing when disabled.
- lwIP state (netif list, routes, NAPT) is not safe to walk from console or HTTP tasks (no core locking); snapshot it on the tcpip thread via `esp_netif_tcpip_exec` (see `show routes` in `cmd_router.c`).
- Stack sizes are tuned (main 7168, sys_evt 4096 in `sdkconfig.defaults`); `ESP_LOG` in event handlers is expensive on stack. Be careful adding large locals in callbacks.
- Web UI output must HTML-escape user-controlled strings (SSIDs, hostnames, etc.) with `html_escape()` in `http_server.c`; passwords must never be echoed back into pages.
- Web UI text is Chinese (UTF-8, 3 bytes per CJK char): size `snprintf` buffers for the worst-case byte length or the build fails with `-Werror=format-truncation`. Keep form button `value` attributes in English (handlers compare them) and only localize the visible label.
- `SCAN_PAGE` is a `snprintf` format string: any `%` in text/CSS pasted into it must be written `%%`; use `PAGE_COMMON_CSS_FMT` rather than `PAGE_COMMON_CSS`.
- Commit messages are short, often reference the GitHub issue (`- issue #276`).
