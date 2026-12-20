# ESP32 NAT Router

This is a firmware to use the ESP32 as WiFi NAT router. It routes between the network of the AP interface and the STA or ETH interface as uplink network. It can also work as a VPN router using WireGuard as uplink.

## Video

A video introduction to the project is on YouTube:

[![ESP32 NAT Router video](https://img.youtube.com/vi/LYB6vbwZsc0/hqdefault.jpg)](https://youtu.be/LYB6vbwZsc0)

[Watch on YouTube](https://youtu.be/LYB6vbwZsc0)

## Other WiFi Router/Repeater Projects
Starting from this code base I started several spin-off projects with slightly differrent scope. These are all (ab)using the ESP as a minimal network device. 

- **Layer 2 WiFi Repeater**: Finally we have it - the **WiFi Repeater**, a layer 2 network bridge between STA and AP (no NAT, no DHCP, just plain frame forwarding in one broadcast domain, i.e. one IP network segment). You currently find it's sources in the [esp32_wifi_repeater](https://github.com/martin-ger/esp32_nat_router/tree/esp32_wifi_repeater) branch of this repo, that is still under development, but it works generally with good performance and makes it a >2$ WiFi extender.
- **WiFi Access Point**: If you have a **W32-ET01 board** and you are looking for a plain ESP32 **Ethernet AP**, or correctly for an **Ethernet to WiFi Layer 2 Bridge**, check out [esp32_eth_wifi_bridge](https://github.com/martin-ger/esp32_eth_wifi_bridge). 
- **Ethernet Router**: If you are looking for an ESP32 NAT router with reverse direction, i.e. **WiFi STA as uplink** (Internet) and **Ethernet as downlink** (LAN), check out [esp32_ethernet_router](https://github.com/martin-ger/esp32_ethernet_router). Here I also experiment with support for the common WIZnet W5500 SPI Ethernet NIC.
- **PPPoE Router**: If you ever consider using the ESP32 as an open-source ISP router, have a look at the [esp32_PPPoE_router](https://github.com/martin-ger/esp32_PPPoE_router). It adds PPPoE as additional Ethernet uplink option. So it could be used directly on an ISP modem.
- **VPN Gateway**: If you need more than a WireGuard uplink, check out the [esp32_vpn_gateway](https://github.com/martin-ger/esp32_vpn_gateway). It adds a **WireGuard server** for up to 8 clients (keys, configs and QR codes generated on the device), so phones and laptops can dial *in* and reach the AP network, and a **LAN gateway** that lets machines on your VPN reach hosts on the uplink network. It runs on the dual-core ESP32 and ESP32-S3 (incl. WT32-ETH01 and ESP32-POE-ISO) and is meant for remote access to IoT networks with low traffic demands.
- **ESP8266 NAT Router/Repeater**: The *grandfather* of all these projects, a feature monster once build on the NONOS-SDK for the [ESP8266](https://github.com/martin-ger/esp_wifi_repeater).

## Use cases for the NAT Router:
- Simple range extender for an existing WiFi network
- An additional WiFi network with different SSID/password and restricted access for guests or IoT devices
- VPN-Router using WireGuard
- Converter from a corporate (WPA2-Enterprise) network to a regular (WPA-PSK) network for simple devices
- Classic WiFi router with Ethernet uplink
- MCP-server to control your network using agentic AI
- Presence detection and network monitoring in a Home Assistant IoT network
- Debugging and monitoring of WiFi devices

## Key Features

- **NAT Routing**: Full WiFi NAT router with IP forwarding (15+ Mbps throughput)
- **WireGuard VPN**: Optional VPN tunnel for upstream traffic with automatic MSS clamping and Path MTU
- **DHCP Reservations**: Assign fixed IPs to specific MAC addresses
- **Port Forwarding**: Map external ports to internal devices
- **Firewall**: Define ACL to restrict or monitor traffic
- **PCAP Capture**: Live packet capture can be streamed to Wireshark or other network tools
- **WPA2-Enterprise Support**: Connect to corporate networks (PEAP, TTLS, TLS) and convert them to WPA2-PSK
- **5 GHz WiFi**: Dual-band support on ESP32-C5 with configurable band preference (auto/2.4 GHz/5 GHz)
- **Ethernet Support**: Use a W32-ET01 board with LAN8720 PHY to get Ethernet uplink
- **Web Interface**: Web UI with password protection for easy configuration
- **Serial Console**: Full CLI for advanced configuration
- **SSH Console**: Network-accessible CLI via SSH (encrypted connection, per-interface binding incl. USB LAN on ESP32-S2)
- **LED Status Indicator**: Visual feedback via plain GPIO LED or addressable LED strip (WS2812/SK6812) with color-coded status
- **OLED Display**: Status display on 72x40 I2C SSD1306 OLEDs (as found on some ESP32-C3 mini boards)
- **MQTT Home Assistant**: Publish telemetry and per-client stats to MQTT with HA auto-discovery
- **MCP Bridge (AI-Ready)**: BETA - Control the router from AI assistants (Claude, etc.) via the Model Context Protocol
- **mDNS**: The router is reachable as `esp32-nat-router.local` via mDNS/Bonjour — no need to look up the IP address.
- **OTA Updates**: Flash new firmware directly from the Web UI

> **Note — this repository is customized for ESP32-C3 (SuperMini):** the Web UI is in Chinese and responsive, and several features listed above have been **removed or disabled** to fit the C3's RAM/flash budget: PCAP Capture, OLED Display, WS2812 LED strip, mDNS (`esp32-nat-router.local`), IPv6, MQTT Home Assistant and WPA2-Enterprise. See [本仓库定制说明](#本仓库定制说明esp32-c3-精简版) below.

## 本仓库定制说明（ESP32-C3 精简版）

本仓库在 [martin-ger/esp32_nat_router](https://github.com/martin-ger/esp32_nat_router) 基础上针对 **ESP32-C3 SuperMini** 做了定制，固件约 1.11 MB（OTA 槽余量约 30%），启动后空闲堆约 125 KB：

- **中文 Web UI**：7 个页面（首页、快速开始、WiFi 扫描、配置、映射、防火墙、VPN）及错误提示、状态文案全部汉化为中文；表单提交按钮仅显示中文标签，`value` 仍保留英文协议值。
- **移动端自适应**：所有页面使用响应式布局，窄屏（≤640 px）下表单自动堆叠为「标签在上、输入框在下」，数据表格可横向滑动，输入框 16 px 防止 iOS 自动缩放；已修复原模板中导致移动端错乱的畸形 `style` 属性。
- **已移除的功能**（节省约 320 KB 闪存、约 30 KB 内存）：
  - PCAP 抓包（TCP 19000、Web 配置区块、`pcap` 命令）
  - OLED 显示（I2C，`set_oled*` 命令）
  - WS2812/SK6812 灯带（RMT，`set_led_strip` 命令）；单颗 GPIO 状态 LED 保留
  - mDNS（`esp32-nat-router.local` 不再可用，请用 IP 访问）
  - IPv6（lwIP 仅 IPv4，NAT 本来也不转发 IPv6）
- **默认关闭的功能**：MQTT Home Assistant、WPA2-Enterprise（配置页对应字段已隐藏）；如其他目标需要可在 `sdkconfig.defaults.*` 中重新启用。
- **稳定性与内存调优**（`sdkconfig.defaults.esp32c3`）：
  - WiFi 缓冲收紧：静态 RX 6、动态 RX/TX 24/24、MGMT SBUF 16、TX BA WIN 16；DHCP 表上限 8。
  - 默认日志级别 WARN，但保留 INFO 编译能力，串口执行 `log_level info` 可在运行时打开详细日志。
  - httpd 任务栈由 16 KB 降至 8 KB（页面生成缓冲改为静态复用）。
- **WiFi 扫描与连接**：扫描列表按信号强度从强到弱排序；连接上游时按 SSID 定向扫描并固定信号最强的 BSSID/信道，失败时自动回退普通连接。
- **板载 LED**：ESP32-C3 SuperMini 蓝灯在 GPIO8、低电平点亮：

  ```text
  set_led_gpio 8
  set_led_lowactive true
  restart
  ```

  若启用后反复出现 `Brownout detector was triggered`，请先检查供电（直连主机 USB 口或带电源 Hub），不要通过降低发射功率来掩盖。

构建方式（ESP-IDF v5.5.1）：

```bash
. $IDF_PATH/export.sh
idf.py -B build_esp32c3 -D SDKCONFIG=sdkconfig.esp32c3 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.esp32c3" build
```

### 变更记录

- 2026-12-21：新增 ESP32-S2 构建目标与 USB LAN 网口（TinyUSB CDC-NCM，独立子网 192.168.5.1/24 + DHCP + NAT），状态页显示 USB LAN IP；修复 TinyUSB 初始化顺序（MAC 字符串被描述符重置覆盖导致 Linux `cdc_ncm` 绑定失败）；Web/SSH 接口绑定放行 USB LAN；S2 默认状态 LED 设为 GPIO15 低有效；扫描页改为分块流式输出，修复 S2 扫描时 500 “Out of memory”；启用板载 2 MB PSRAM（WiFi/lwIP 动态缓冲、Web 静态缓冲、扫描结果优先走 PSRAM），状态页显示内存占用（空闲/总量/百分比），主页状态每 3 秒自动刷新；配置/快速开始/VPN 页面的密码与密钥输入框回填当前值（STA 密码仅在 SSID 与已保存一致时回填，扫描预填新 SSID 时留空），VPN 密钥清空可保存；SSH 远程控制台新增 USB LAN 绑定选项（`RC_BIND_USB`，配置页“绑定接口”增加 USB 复选框），S2 默认开启 SSH 服务并默认勾选 AP + USB，升级时旧配置自动补上 USB 绑定，命令行 `remote_console bind` 支持 `usb`；Web 界面访问（危险操作区）同样新增 USB 复选框并默认勾选，独立于 AP 位控制 USB 口 Web 访问，命令行 `web_ui bind` 支持 `usb`/`all`；修复 AP 热点密码无效问题（wifi_init 误把 SSID/密码写入 `ap_config.sta` 而非 `ap_config.ap`，导致热点始终开放），并校验热点密码长度：非空但不足 8 字符时 Web/快速开始/命令行均拒绝保存并提示（WPA2/WPA3 要求 8-63 个字符），不再静默变成开放热点。
- 2026-12-20：移除 PCAP、OLED、WS2812 灯带、mDNS、IPv6；默认关闭 MQTT HA 与 WPA2-Enterprise；WiFi 缓冲与 httpd 栈收紧；扫描排序与最强 BSSID 连接；7 个页面完成移动端响应式适配并修复畸形属性。

## ESP32-S2 分支与 USB LAN 网口

分支 `esp32s2-usb-lan` 在保留上述全部功能的基础上新增 **ESP32-S2** 目标，并把 S2 唯一的 USB OTG 口（GPIO19/20）做成一个 **USB 有线 LAN 口**（TinyUSB CDC-NCM 网卡），相当于给路由器增加一个下游网口：

- **网络拓扑**：`上游 WiFi STA / ETH <--NAT--> USB LAN 192.168.5.1/24 <--USB--> 电脑/设备`。USB LAN 使用独立子网，拥有自己的 DHCP 服务器（默认分配 192.168.5.x）和 NAPT；客户端接入后可直接上网，也可访问 `http://192.168.5.1/` 的 Web UI / 串口控制台。
- **免驱**：CDC-NCM 由 Linux（`cdc_ncm`）、Windows 10+、macOS 10.15+ 原生支持，插上即可识别为 USB 以太网网卡。
- **配置项**（`main/Kconfig.projbuild` → `USB LAN (TinyUSB)`）：
  - `CONFIG_USB_LAN_ENABLE`（S2 默认开启）
  - `CONFIG_USB_LAN_IP`（默认 `192.168.5.1`）
  - `CONFIG_USB_LAN_NETMASK`（默认 `255.255.255.0`）
  - USB 网卡 MAC 由 WiFi STA MAC 派生（本地管理地址），与 lwIP 接口 MAC 不同。
  - USB LAN 的 NAT 跟随全局 `ap_nat` 设置（关闭 NAT 即路由模式），DHCP 下发的 DNS 跟随 AP 的 DNS 设置并随上游获取 IP 同步更新。
- **Web UI / 控制台访问**：USB LAN 与 AP 口同属本地管理接口，Web UI 和 SSH 远程控制台都有独立的 `RC_BIND_USB` 绑定位（配置页“危险操作区 → Web 界面访问”和“远程控制台 → 绑定接口”中均有 USB 复选框，默认勾选；旧固件升级时会自动补上 USB，默认可直接访问 `http://192.168.5.1/`）。取消 Web 的 USB 勾选并保存后 USB 口上的 Web 访问会立即断开（可通过 SSH 或串口执行 `web_ui bind all` 恢复）；SSH 取消 USB 后 USB 口上的 SSH 连接会被立即拒绝。S2 固件默认启用 SSH 服务并默认勾选 AP + USB，因此插上 USB 后可直接 `ssh <任意用户名>@192.168.5.1`（密码为路由器密码/Web 登录密码，需先设置）；命令行也可用 `web_ui bind ap,usb` / `remote_console bind ap,usb` 调整。
- **板载 LED**：S2 默认配置为 **GPIO15、低电平点亮**（`CONFIG_LED_GPIO_DEFAULT=15`、`CONFIG_LED_LOWACTIVE_DEFAULT=y`，可用 `set_led_gpio` / `set_led_lowactive` 覆盖并存入 NVS）。
- **OTA 升级**：可通过 USB LAN 的 Web UI 上传固件，也可用 AP 口（`http://192.168.4.1/api/ota-upload`）上传，例如：
  `curl --interface wlp1s0 --data-binary @build_esp32s2/esp32_nat_router.bin -H "Content-Type: application/octet-stream" http://192.168.4.1/api/ota-upload`
- **串口控制台**：USB 口被网卡占用后，控制台自动改到 **UART0**（GPIO43 TX / GPIO44 RX，115200 8N1），见 `sdkconfig.defaults.esp32s2`；烧录仍可用 ROM USB 下载模式或 UART0。
- **PSRAM 利用**（板载芯片为 ESP32-S2FNR2，4 MB Flash + 2 MB PSRAM）：`sdkconfig.defaults.esp32s2` 已开启 `CONFIG_SPIRAM=y`（Quad，40 MHz，`SPIRAM_USE_MALLOC`）。WiFi/lwIP 动态缓冲优先分配到 PSRAM（`SPIRAM_TRY_ALLOCATE_WIFI_LWIP=y`），大于 4 KB 的 `malloc` 默认走 PSRAM（`SPIRAM_MALLOC_ALWAYSINTERNAL=4096`），内部 RAM 预留 32 KB 给 DMA/任务栈（`SPIRAM_MALLOC_RESERVE_INTERNAL=32768`）；Web 服务器的 8 KB 静态页面缓冲放入 PSRAM 的 `.ext_ram.bss`（`EXT_RAM_BSS_ATTR`），WiFi 扫描结果缓冲也优先从 PSRAM 分配。状态页新增「内存」一行显示内存的空闲/总量及空闲百分比（S2 同时显示内部 RAM 与 PSRAM，无 PSRAM 的 C3 只显示内部 RAM）；主页状态表每 3 秒通过 `/api/status` 自动刷新（连接数、上游信号、IP、内存、流量、运行时间等），标签页隐藏时暂停轮询。
- **资源占用**：S2 固件约 1.08 MB（OTA 槽余量 31%），链接后 DIRAM 静态占用约 84.7%，运行时内部 RAM 空闲约 47 KB（另有 32 KB 保留池）、PSRAM 空闲约 1.9 MB。NCM 的 NTB 静态缓冲已从默认 3×3200 缩减为 2×2048 字节/方向（Linux 要求的最小值），以适配 S2 的 320 KB SRAM。
- **说明**：esp_tinyusb 固定使用 3.0.1 的 **NCM** 模式；该版本的 ECM/RNDIS 模式默认描述符缺少网络接口、且未编译 `tinyusb_net.c`，暂不可用。

构建方式（ESP-IDF v5.5.1）：

```bash
. $IDF_PATH/export.sh
idf.py -B build_esp32s2 -D SDKCONFIG=sdkconfig.esp32s2 \
  -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.esp32s2" build
```

`build_all_targets.sh` 已包含 `esp32s2` 目标，产物输出到 `firmware_esp32s2/`。

The maximum number of simultaniously connected WiFi clients is 8 (5 on the ESP32c3) due to RAM limitations (uses about 5KB per client). Each of the features: Web Interface, PCAP Capture, Wireguard VPN, SSH Console, WPA Enterprise and MQTT Home Assistant require several KB of additional RAM. So using all of them at once will probably burst the ESP32's ressources. Unused/disabled features are optimized for minimal to no RAM usage. Have a look at remaining heap size if in doubt.

## First Boot

After first boot the ESP32 NAT Router will offer a WiFi network with an open AP and the ssid "ESP32_NAT_Router". Configuration can either be done via a web interface or via the serial console.

1. Connect to the **ESP32_NAT_Router** WiFi network
2. Open **http://esp32-nat-router.local** (or http://192.168.4.1) in your browser
3. Configure your upstream WiFi and AP settings on the Getting Started page
4. Click **Save & Reboot**

<img src="https://raw.githubusercontent.com/martin-ger/esp32_nat_router/master/UI_Index.png">

## Flashing Pre-built Binaries

### Web Installer (Easiest)

Flash directly from your browser — no tools or command line required:

**[Open Web Installer](https://martin-ger.github.io/esp32_nat_router/)**

Requires a browser with Web Serial API. Select your firmware variant (WiFi or Ethernet) and click "Connect & Install".

### esptool (Command Line)

Install [esptool](https://github.com/espressif/esptool) and flash using the pre-built binaries from the `firmware_*` directories. Example for ESP32:

```bash
esptool.py --chip esp32 \
--before default_reset --after hard_reset write_flash \
-z --flash_mode dio --flash_freq 40m --flash_size detect \
0x1000 firmware_esp32/bootloader.bin \
0x8000 firmware_esp32/partition-table.bin \
0xf000 firmware_esp32/ota_data_initial.bin \
0x20000 firmware_esp32/esp32_nat_router.bin
```

Pre-built binaries are available for: **ESP32**, **ESP32-C3**, **ESP32-C5**, **ESP32-C6**, **ESP32-S3**, and **WT32-ETH01** (Ethernet).

See the [Installation](https://github.com/martin-ger/esp32_nat_router/wiki/Installation) wiki page for all chip-specific commands.

## Documentation

Full documentation is available in the [Wiki](https://github.com/martin-ger/esp32_nat_router/wiki):

| Page | Description |
|------|-------------|
| [Web Interface](https://github.com/martin-ger/esp32_nat_router/wiki/Web-Interface) | Web UI pages, security, backup/restore |
| [WiFi and Network](https://github.com/martin-ger/esp32_nat_router/wiki/WiFi-and-Network) | DHCP reservations, port forwarding, WPA2-Enterprise, TTL, DNS |
| [Firewall](https://github.com/martin-ger/esp32_nat_router/wiki/Firewall) | ACL packet filtering rules and configuration |
| [Packet Capture](https://github.com/martin-ger/esp32_nat_router/wiki/Packet-Capture) | PCAP streaming to Wireshark |
| [WireGuard VPN](https://github.com/martin-ger/esp32_nat_router/wiki/WireGuard-VPN) | VPN tunnel configuration and server setup |
| [Remote Console](https://github.com/martin-ger/esp32_nat_router/wiki/Remote-Console) | Network-accessible CLI via TCP |
| [Security](https://github.com/martin-ger/esp32_nat_router/wiki/Security) | Hardening guide: interface binding, VPN, ACL, credential handling |
| [MQTT Home Assistant](https://github.com/martin-ger/esp32_nat_router/wiki/MQTT-Home-Assistant) | MQTT telemetry with HA auto-discovery |
| [MCP Bridge](https://github.com/martin-ger/esp32_nat_router/wiki/MCP-Bridge) | AI assistant integration via Model Context Protocol |
| [CLI Reference](https://github.com/martin-ger/esp32_nat_router/wiki/CLI-Reference) | Full command listing for the serial/remote console |
| [NVS Storage](https://github.com/martin-ger/esp32_nat_router/wiki/NVS-Storage) | Reference of all persisted configuration keys |
| [Hardware](https://github.com/martin-ger/esp32_nat_router/wiki/Hardware) | LED status, OLED display, antenna switch, factory reset |
| [WT32-ETH01](https://github.com/martin-ger/esp32_nat_router/wiki/WT32-ETH01) | Ethernet uplink variant (LAN8720 PHY) |
| [Installation](https://github.com/martin-ger/esp32_nat_router/wiki/Installation) | Flashing pre-built binaries |
| [Building](https://github.com/martin-ger/esp32_nat_router/wiki/Building) | Compiling from source with ESP-IDF or PlatformIO |

## Building from Source

```bash
idf.py menuconfig    # Enable LWIP IP forwarding, NAT, and L2-to-L3 copy
idf.py build
idf.py flash monitor
```

See the [Building](https://github.com/martin-ger/esp32_nat_router/wiki/Building) wiki page for PlatformIO, WT32-ETH01, and multi-target build instructions.

## Performance

The performance of the Router depends on several factors, of course including WiFi signal strength and congestion of the used frequencies. Expect something in the range from 5 - 15 mbps under reasonable conditions. Single video streams should be possible, but it is not intended as a 2$ full replacement for a professional home router.

Internally the speed depends on the processing power of the used ESP32 chip (single core vs. dual core, clock speed) and available RAM for buffering. All "hot pathes", i.e. the direct routing of packets are optimized, any additional features, especially VPN, ACL processing, per client statistics, and packet capturing, introduce some delays. If you need maximum speed, dynamically disable all unused features in the configuration. However in default config everything is already disabled, the only major feature, that is running, is the web interface. Especially on the C3 and C5 with small RAM (and combined DRAM and IRAM) disabling it can result in an additional performance boost, due to the additional buffer space. If required, you can re-enable it via the remote console at any time (with a reboot).

## Licence

The WireGuard submodul has the following licence_
```
Copyright (c) 2021 Kenta Ida (fuga@fugafuga.org)

The original license is below:
Copyright (c) 2021 Daniel Hope (www.floorsense.nz)
All rights reserved.

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:
* Redistributions of source code must retain the above copyright notice, this
  list of conditions and the following disclaimer.
* Redistributions in binary form must reproduce the above copyright notice, this
  list of conditions and the following disclaimer in the documentation and/or
  other materials provided with the distribution.
* Neither the name of "Floorsense Ltd", "Agile Workspace Ltd" nor the names of
  its contributors may be used to endorse or promote products derived from this
  software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

Author: Daniel Hope <daniel.hope@smartalock.com>
```
