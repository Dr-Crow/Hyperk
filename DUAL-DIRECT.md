# Optional direct Ethernet + Wi-Fi management (experimental)

This fork starts from Hyperk 0.0.6, upstream commit
`10d2fc53d8d5aeb11a444257248643c92f782ce4`. The stock profile retains the
original Ethernet-first/Wi-Fi-fallback control flow. The experimental profile is
opt-in **at compile time**, for the GL-C-616WL-class ESP32 board only. The vendor
closed backend is still needed; this is not a claim of a fully open-source driver.

## Network contract

- Ethernet: static controller `10.254.254.2/30`, peer `10.254.254.1/30`.
  No configured DHCP client, gateway or DNS on that interface. Standard Arduino ETH.begin may briefly initialize DHCP before static setup, so start with the cable disconnected/no DHCP peer; failed static address/netmask/gateway/priority readback stops ETH and retries at 10s intervals. Before use, check that this subnet
  is not already routed/used anywhere on the LAN. Do not attach this direct
  port to a shared LAN. Optional compile flags can replace the first three
  octets (`HYPERK_DIRECT_A`, `HYPERK_DIRECT_B`, `HYPERK_DIRECT_C`);
  the prefix must be RFC1918.
- Wi-Fi: existing stored SSID/credentials, ordinary DHCP and normal management
  route. No credential is in this source. It starts independently, retries at
  15-second intervals and does not switch into AP-only mode or schedule a reboot
  merely because the Wi-Fi connection fails. If no saved Wi-Fi credentials,
  use the directly attached peer to manage the controller's existing HTTP UI.
  Return to stock firmware using separately verified recovery if both links
  are unavailable. No manufacturer support or automatic fallback is implied.
- UDP DDP 4048, realtime 21324, raw RGB 5568 bind the dedicated local destination
  IP only. This is a local-address restriction rather than an interface ACL,
  source-IP filter, peer authentication or network firewall. The pinned
  NetworkUDP socket descriptor is private; pre-parsing a datagram causes
  the proprietary backend's later parsePacket() to see no new packet.
  Do not patch the backend or claim SO_BINDTODEVICE enforcement. HTTP management and mDNS are the unchanged backend, not
  restricted to Wi-Fi alone; use DHCP reservation/IP for reliable access.
  No bridge, NAT, IP forwarding or WAN exposure is introduced.
- ETH retry is independently rate-limited; both link losses preserve the other
  link. Direct sockets close/discard queued data on ETH drop and rebind when
  link returns. The backend's ordinary stream-loss black timeout is unchanged.
  Wi-Fi DNS is snapshotted/restored if late Ethernet setup retries after STA
  association; a concurrent DHCP renewal may race this sequence and requires
  actual network testing. mDNS only starts after an interface is usable; verify
  it re-announces after link changes or use the known numeric DHCP reservation.
- If the wired port is unplugged, the dual profile deliberately does **not**
  fall back to Wi-Fi streaming: management remains available, but the LEDs
  should time out/off. Verify that behavior on the actual hardware before use.

## Build and test (no device interaction)

The exact board environment name is retained so the upstream build uses the
correct v0.0.6 vendor archive. PlatformIO Core >=6.1.19, platform
`pioarduino/platform-espressif32#55.03.39` and its Arduino ESP32 3.3.9 toolchain
are required. Build with a dedicated PIO core directory and output dirs.
Do not invoke any upload, monitor or flash targets.

```sh
tests/dual-direct/check.sh
# from the project directory, using the isolated venv's pio:
PLATFORMIO_BUILD_DIR="$PWD/.build/stock" pio run -e esp32-GLEDOPTO_GL_C_616WL
PLATFORMIO_BUILD_DIR="$PWD/.build/dual" PLATFORMIO_BUILD_FLAGS="-DHYPERK_DUAL_DIRECT=1" \
  pio run -e esp32-GLEDOPTO_GL_C_616WL
```

The test compiles the real main.cpp with stub network interfaces, not a
second implementation of the firmware policy. It verifies stock initialization,
dual boot, independent connection loss and rebind, retry wraparound, delayed
Ethernet/static-IP setup, DNS preservation and failed UDP binds, plus no-credential
operation. The host test alone does not exercise actual TCP/IP stack routing, Wi-Fi hardware,
vendor backend, LED timing, actual LED startup/timeout state or OTA. An ESP32 compile is only source/link validation. See the limited attended bench results below; the firmware is not broadly hardware qualified.

## Acceptance and recovery gate

1. Do not flash the working controller in its current mounted/powered state.
   Before any future attended test confirm safe strip power isolation/brightness,
   strip uncoiled, LED output disabled on TV, and current controller black.
2. Capture two matching current Hyperk flash reads using a documented,
   authorized USB bench procedure (older WLED backup does not qualify), preserve
   current config export and digest, exact official v0.0.6 recovery image,
   known USB boot/reflash path, and tested host driver. Confirm real device
   identity first. Keep backups private. Do not erase/repartition by default.
3. Prefer a spare same-board controller with LED strip and external DC load
   disconnected for the first flash; only consider OTA or other changes once exact backup/rollback and
   explicit user permission are established. Stock image must remain on hand.
4. Initially keep the TV untouched. Use a spare computer's otherwise unused
   NIC and direct cable, no default gateway, to set peer .1/30 temporarily;
   management computer stays on existing Wi-Fi. Validate HTTP on both links,
   Ethernet address and no gateway, concurrent management, black DDP at 60/120
   target, loss of Ethernet/Wi-Fi independently, replug, reboot persistence,
   stream timeout/black, no unintended outbound routes and no configuration
   loss. Compare stock official path under the same conditions.
5. Only after successful spare bench validate the LG. Stock LG webOS normal
   settings switch between one active link; simultaneous Wi-Fi management and
   Ethernet requires a second active interface and verified temporary scoped
   static-IP/routing support. Use only an attended, reversible, explicitly authorized network configuration. Do not bypass network manager, change firewall, or install
   persistent hooks as a first test.
6. Roll back by stopping sender, confirming lights black, disconnecting direct
   cable, and restoring stock controller via approved USB recovery. Restore the
   saved config only after confirming version/board and reading current state;
   verify original management access and idle status. Avoid powering the LEDs
   during any reboot/flash until electrical safety is established.

Stock LAN IPs, SSIDs, credentials, backup images and full config exports belong
outside this public-source fork.

## Limited hardware verification

The implementation was built both with and without the opt-in flag using
PlatformIO Core 6.2.0, pioarduino 55.03.39, Arduino ESP32 3.3.9 and
ESP-IDF 5.5.4. Host tests passed for both profiles, link recovery, failed
configuration/readback, and missing credentials.

An attended ESP32 GL-C-618WL bench (vendor GL_C_616WL build profile) with
the LED strip disconnected verified independent Wi-Fi management and
direct wired addressing. A direct peer sent 2,400 all-zero RGBW DDP
datagrams over 20 seconds at 120 Hz; sender late/errors were zero.
With two logical 150-pixel RGBW outputs configured, 22 full-window receiver
samples were 119–121 FPS (median 120), with zero sampled skips. An initial
partial window reported five skips; this is not a claim of universally
lossless delivery. Wi-Fi management remained responsive during the test,
and the original configuration was restored.

This tested transport and renderer counters, not unique optical frames,
strip power, actual LED output, end-to-end capture or display synchronization.
Single-chain RGBW timing remains a physical limitation. Hardware
link-loss/reconnect, DNS races, startup/timeout behavior and broader
board compatibility still require attended qualification.
