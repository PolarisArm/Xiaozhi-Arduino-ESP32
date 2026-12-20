# Wi-Fi manager

All in `include/net/`. Settings are in `include/app/app_config.h`.

| File | Job |
|---|---|
| `WifiManager.h` | the decisions: connect, retry, reconnect, open the setup network. The state table is at the top of the file |
| `WifiStore.h` | the saved home network in flash (the only code that reads or writes it) |
| `WifiPortal.h` | the setup network and its web server (`/`, `/scan`, `/save`, `/status`) |
| `WifiPortalPage.h` | the HTML page |
| `../ui/WifiBanner.h` | draws the short on-screen messages (IP address, setup hints) over any app |

## What is saved where
| Data | Where | Changed by |
|---|---|---|
| **Setup network name and password** (`DeskBot-Setup`, `deskbot-setup`) | **in the source**, `WIFI_AP_SSID` / `WIFI_AP_PASSWORD` in `include/app/app_config.h`; compiled into the firmware, not stored in flash | editing the file and flashing again |
| **Your home Wi-Fi** (name + password typed on the page) | flash, NVS namespace `wifi`, keys `ssid` and `pass` (`WifiStore.h`) | the setup page, or Settings -> Wi-Fi -> triple click twice (forget) |
NVS is not encrypted. The setup password is public in the source: set your own.

## Behavior
1. Boot with a saved network: connect (each attempt `WIFI_CONNECT_TIMEOUT_MS`).
2. Nothing saved, or `WIFI_MAX_RETRIES` attempts failed: open the setup network `DeskBot-Setup` with a captive-portal page.
3. Connected and the link drops: reconnect the same way, then the setup network. While the setup network is open it retries the saved network every `WIFI_AP_RETRY_MS`.
4. Setup page: pick or type the network, enter the password, Connect. The page shows the result. A typed network is saved **only after it connected**; a wrong one never replaces a good saved one. The setup network closes `WIFI_AP_HOLD_MS` after success. No restart is needed.
5. Forget: Settings -> Wi-Fi page -> triple click, then again within 3 s.

## What shows on the OLED (any app, bottom of the screen)
| When | Message | Time |
|---|---|---|
| you connected a new network from the setup page | `Wi-Fi connected`, the network name, `IP x.x.x.x` | 8 s |
| normal boot / reconnect with the saved network | nothing (the Settings Wi-Fi page shows the IP) | - |
| the setup network opens | `Wi-Fi setup`, `Join DeskBot-Setup`, `pass ...` | 12 s |
| a phone joins the setup network | `Open in browser`, `http://192.168.4.1` | 15 s |
The Settings app (Wi-Fi page) shows the same information permanently.

## API (what other code may call)
`wifiManager.state()`, `connected()`, `ssid()`, `ip()`, `rssi()`, `hasCredentials()`, `apActive()`, `apSsid()`, `apPassword()`, `apIp()`, `notice()`, `reconnect()`, `forget()`.
Xiaozhi never connects by itself: `Xiaozhi.useExternalWifi()` (called in `setup()`) makes its Wi-Fi board only report connect / disconnect.

## Tests
`tools/host_tests/` checks the state machine and the page logic on a PC with fake Arduino classes (see its README). That does not replace a test on the device with a phone.
