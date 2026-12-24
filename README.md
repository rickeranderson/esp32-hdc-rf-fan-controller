# Britton ceiling fan RF bridge

Control a Home Decorators Collection Britton 52-inch LED fan (box item 1005 823 667) from Home Assistant using an ESP-WROOM-32 development board, CC1101 and ESPHome. All six DL-4112 commands from fancontroller-esp32-2.ino are built in. No initial learning is required.

## Bench wiring

Disconnect USB before wiring. Use short leads, 3.3 V logic and common ground. Use the GPIO numbers printed on the board. With the **component side facing you and SMA pointing right**, the [module drawing](Docs/cc1101-433mhz_05.png) shows the following pairs from top to bottom. Check pin 1 before connecting from underneath because the view flips.

| Outer column | ESP32 | Inner column | ESP32 |
|---|---|---|---|
| 1 GND | GND | 2 VDD | 3V3 |
| 3 GDO0 | GPIO25 | 4 CSN | GPIO27 |
| 5 SCK | GPIO18 | 6 MOSI | GPIO23 |
| 7 MISO | GPIO19 | 8 GDO2 | GPIO26 |

Fit the antenna before transmitting. Power via the ESP32 USB port. GDO2 receives pulses. GDO0 shares the transmitter pin with the ESPHome CC1101 driver so it can release the line in receive mode.

## Install

Use ESPHome 2026.12.2 as the reference version. From this directory in PowerShell, with Python installed, skip the first two lines if the local environment is already set up.

```powershell
python -m venv .venv
.venv/Scripts/python -m pip install esphome==2026.12.2
if (!(Test-Path secrets.yaml)) { Copy-Item secrets.example.yaml secrets.yaml }
```

Edit the ignored secrets.yaml. Supply your 2.4 GHz Wi-Fi credentials. Keep existing random API and OTA credentials if already generated. For a fresh copy, replace both placeholders with unique values. These commands generate the API encryption key and OTA password respectively.

```powershell
python -c "import secrets,base64; print(base64.b64encode(secrets.token_bytes(32)).decode())"
python -c "import secrets; print(secrets.token_hex(20))"
.venv/Scripts/esphome config fan.yaml
.venv/Scripts/esphome run fan.yaml
```

Use a USB data cable and select the serial port for the first flash. Later runs can use OTA. In Home Assistant open Settings > Devices & services > ESPHome, select the discovered bridge or add ceiling-fan-bridge.local by host or use its IP. Enter fan_api_key when prompted. When using Device Builder keep frames.h beside fan.yaml and merge the four secrets into its secrets file.

## Built-in commands

Leave **Use learned codes** off and test Fan low, then Fan off. The sketch and [manual](Docs/HD_CeilingFan_Remote/user-manual.pdf) both identify Fan off. Check existing automations for the change from Fan power.

| Button | Decimal code |
|---|---:|
| Fan low | 1591 |
| Fan medium | 1583 |
| Fan high | 1567 |
| Fan off | 1597 |
| Reverse | 1595 |
| Light toggle | 1598 |

The sketch uses 303.941 MHz and [Arduino RC-Switch protocol 11](https://github.com/sui77/rc-switch/blob/master/RCSwitch.cpp) with a 332 microsecond pulse. Each press sends 12 bits most significant first followed by sync, three times. In low/high pulse units, zero is 1/2, one is 2/1 and sync is 36/1. Each frame lasts 24.236 ms. ESPHome retains GPIO25 for TX instead of the sketch's GPIO2 and requests 0 dBm. The sketch left power at the library default.

## Optional learning

Turn **Use learned codes** on to use saved captures for all six buttons. Unlearned slots are blocked in this mode. Turn it off to return to built-in commands without erasing captures. The switch remembers its setting.

1. Confirm the handheld controls the fan. Keep DIP switches 1-4 at **off, off, on, on** as [recorded](Docs/HD_CeilingFan_Remote/remote_settings.md). Learning includes the address. Relearn after any change.
2. On the bridge device page under Configuration press **Learn Fan low**. Within 15 seconds press Low on the handheld for about half a second near the bridge. The original remote can operate the fan during learning.
3. Wait for **RF status** to show **Saved**. Test **Fan low** with the remote released. Repeat for medium, high, power, reverse and light. Let the blades stop before testing reverse. Wait at least one second between commands.
4. Leave power connected for at least two minutes after learning to allow deferred flash writes. Reboot and verify replay. Learning again replaces only the selected slot on a successful capture. A timeout preserves its previous contents.

The buttons represent presses. The fan supplies no state feedback. “Replay requested” cannot confirm the fan responded. Avoid automatic retries of toggle commands.

## RF evidence and troubleshooting

The [FCC report](Docs/HD_CeilingFan_Remote/test-report.pdf) for Y7ZDL4112T specifies **303.941 MHz**. Section 4.6 and the plots on PDF pages 15-18 show a 25.1 ms period and 13 marks around 320 or 640 microseconds. The metadata filename hint of 303.875 MHz is less specific than the measurements. The report contains no six-button code table.

The radio uses ASK/OOK. The following settings apply only to learned codes. During learning it averages two similar 13-mark captures, preserving the spaces. Replay sends four copies with the measured period at a requested 0 dBm. These are initial engineering choices pending hardware tests. Any matching transmitter nearby can be learned while armed. Use one remote at a time.

- If the radio fails setup, inspect 3V3, ground, CSN and SPI wiring in the USB logs.
- If learning times out, check GDO2, try different distances and repeat. For diagnosis temporarily add `dump: raw` under remote_receiver in fan.yaml, reflash and collect a short log for each key. Remove the dump after testing because noise can flood logs. Compare pulse counts and gaps with frames.h before changing the filter.
- If button presses do nothing, check GDO0 and test close to the fan. The [TI CC1101](https://www.ti.com/product/CC1101) covers 300-348 MHz. The pictured module and antenna are marketed for 433 MHz, so range and sensitivity at 303.941 MHz need checking. The carrier setting follows the handheld.
- To exercise the pulse logic on a desktop, compile test_frames.cpp with a C++17 compiler and run the executable. These synthetic tests cannot confirm the over-the-air protocol.

## Printable enclosure

Print [base](enclosure/base.stl) and [lid](enclosure/lid.stl) in their supplied orientations at 100% in mm. Suggested start is PETG, 0.2 mm layers, three walls and no supports. Closed body is 72 x 66 x 38.4 mm excluding screw heads and external connectors. Use four M3 x 10 mm plastic thread-forming screws in the 2.5 mm pilots. Test one pilot for fit and tighten by hand.

With USB on the left and SMA on the right, place both boards component-side up, pins down. Fit low-profile leads first. Use thin insulating foam tape on the two central pads for the ESP32 and the single pad for the radio. Keep the ESP32 antenna end clear of wiring. Align the connectors with the slots and hold the radio when tightening the antenna. Dry-fit before bonding.

The [ESP32 drawing](Docs/esp32-esp-32d-cp2012-esp32-devkitc-32_04.png) gives 51.5 x 26 mm. The [radio drawing](Docs/cc1101-433mhz_04.png) lists 28 mm length but the width label conflicts with the image proportions. Verify the actual PCB, underside components and cable bends. The supports leave 18.6 mm underneath and 15 mm above their tops including tape and PCB. Adjust support height or slots in [model.py](enclosure/model.py) if needed. Regenerate with Python after installing manifold3d==4.0.0 and numpy using `python enclosure/model.py`. The generator checks for one connected solid per part and two triangles per edge. Physical fit remains untested.
