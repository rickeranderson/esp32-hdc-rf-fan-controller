# Britton RF bridge and stereo voice satellite

Control a Home Decorators Collection Britton 52-inch LED fan (box item 1005 823 667) from Home Assistant using ESPHome and a CC1101. All six DL-4112 commands from fancontroller-esp32-2.ino are built in. No initial learning is required.

## Choose the hardware first

| Build | Firmware | Hardware and status |
|---|---|---|
| RF bridge | [fan.yaml](fan.yaml) | Original ESP-WROOM-32, four pixels and [printable enclosure](#printable-enclosure) |
| Stereo prototype | [stereo.yaml](stereo.yaml) on A and [dsp.yaml](dsp.yaml) on B | Two ESP32-S3 N16R8 boards, eight pixels, three microphones, two amps and speakers. Bench validation pending. |

**Update both S3 boards together.** Revision 3 changes the SPI frame size and tags. Update both boards before reconnecting the harness. A mixed pair will stay offline. The electronics below use wiring revision 4 with the same revision 3 SPI protocol. The original RF bridge remains independent.

**These pin maps differ.** The [original bench wiring](#bench-wiring), four-pixel notes and printable parts below apply only to the original bridge. Both builds share the RF commands, learning behavior and yellow glitch followed by a purple pulse.

## Dual-S3 stereo prototype

[Parts and dimensions](#stereo-parts-and-dimensions) · [CAD and casting](#stereo-enclosure) · [Print settings](#recommended-print-settings) · [Wiring](#system-schematic) · [Flash both boards](#flash-and-test-the-stereo-pair) · [Home Assistant](#home-assistant-setup) · [Fan package](#optional-bedroom-fan) · [First tests](#first-tests-and-troubleshooting) · [Bench checks](#hardware-acceptance-checklist)

![Stereo enclosure with three microphone ports, three labelled keys, four grille fields and eight concealed pixels](concept/exterior.png)

Board A runs ESPHome, Home Assistant Assist, local **Okay Nabu** detection, the stereo media player, controls, LEDs and CC1101. Board B is a dedicated audio processor with no configured radio or network stack. It runs an ESPHome external component on ESP-IDF. Both targets share [the S3 board configuration](s3-board.yaml) and require 16 MB flash and 8 MB octal PSRAM.

### System schematic

[**Print the seven-sheet schematic**](Docs/stereo-wiring.pdf) · [Zoomable SVG](Docs/stereo-wiring.svg) · [Wire checklist (CSV)](Docs/stereo-wiring.csv) · [Full-size pin map](Docs/stereo-pinout.svg)

**Read the pads from the antenna end.** With the components facing you and USB at the bottom, J1 is on the left and J3 on the right. Count **each column** from 1 to 22. For example, **A J3-09 GPIO39** is the ninth pad down the right side of board A. The physical numbers follow [Espressif’s DevKitC-1 header tables](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html#header-block). Match the labels and verify the 5 V input on both AITRIP boards before soldering. The drawing assigns specific ground pads to make routing repeatable. All grounds are common.

![Component-side pin maps for boards A and B with each GPIO, physical pad number and wiring assignment](Docs/stereo-pinout.svg)

Use **sheet 01** for the component side and **sheet 07** for the mirrored solder side. Sheets **02–06** cover power, the board link and five jumpers, stereo amps, microphones, then radio and deck wiring. The PDF footer links jump between sheets. In the checklist, read **Connect via** before joining terminals. A resistor or capacitor in that column goes between the two endpoints.

| Link signal | Main A · pad / GPIO | Array B · pad / GPIO | Direction |
|---|---|---|---|
| SCLK | J3-09 / GPIO39 | J1-18 / GPIO12 | A → B |
| MOSI, L/R playback references | J3-08 / GPIO40 | J1-17 / GPIO11 | A → B |
| MISO, processed speech | J3-07 / GPIO41 | J1-19 / GPIO13 | B → A |
| CS, active low | J3-06 / GPIO42 | J1-16 / GPIO10 | A → B, R1 10 kΩ pull-up to B J1-01 (3V3) |
| Ready | J1-10 / GPIO17 | J1-11 / GPIO18 | B → A, active high |
| Common return | J3-22 / GND | J3-22 / GND | Run alongside the link |

Keep the SPI wiring short and route ground alongside it. Reserve A39–42 for the link instead of external JTAG. Leave GPIO35–37 free for octal memory. Check the actual breakout labels before wiring.

To regenerate all four files, install ReportLab with `python -m pip install reportlab` and run `python Docs/stereo_wiring.py` from the repository root using Python 3.12 or later. Keep the [drawing source](Docs/stereo_wiring.py) in sync with the firmware.

**Main board A**

- Radio on SPI2. Connect SCK/MOSI/MISO/CSN to 12/11/13/10, GDO0 to 4 and GDO2 to 5. Use A 3V3 and common GND. Fit the antenna before transmitting.
- Both MAX98357A modules share BCLK 6, LRC 7 and DIN 8. Add three physical jumpers **6 → 1, 7 → 2, 8 → 15** on A. They let the second I²S receiver sample the actual stereo output for echo reduction. Verify the modules use standard I²S.
- On the left amp connect SD_MODE to 5 V. On the right use 33 kΩ from 5 V to SD_MODE and 10 kΩ from SD_MODE to ground. Measure with the module connected. Right selection needs 0.77–1.4 V and left needs above 1.4 V. Check onboard pull resistors. Each 8 Ω speaker connects only across its own OUT+ and OUT−. **Never ground or join speaker negatives.** See the [MAX98357A guide](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp?view=all).
- Connect **A14 → 330 Ω → DIN 1**. Fit the resistor at the first of eight 5 V WS2811s. Connect DOUT to the next DIN, power in parallel, and add 1,000 µF rated at least 10 V across the first supply input. The tested string accepts direct 3.3 V data. This leaves less logic margin on a 5 V string. Keep the lead short with a ground return alongside it and check for flicker under load. Keep RMT allocation at 96 symbols so the radio can coexist with the pixels.
- Facing the front grille, wire the normally open keys from left to right to **A47 (−), A18 (Assist), A21 (+)**. Each closes to GND with a 20 ms debounce on both edges. Leave A9 and B EN externally unconnected. There is **no hardware microphone mute**. B powers the microphones whenever its 3V3 rail is live.

**Array board B**

- Feed all three [INMP441s](https://product.tdk.com/system/files/dam/doc/product/sw_piezo/mic/mems-mic/data_sheet/inmp441.pdf#page=11) from B 3V3 and common GND. Connect B4 to all SCK pins and B5 to all WS pins. Add two physical jumpers **4 → 8 and 5 → 9** on B. These clock the second receiver from the first.
- Rear M1 and front-left M2 share SD on B6. Strap M1 L/R low and M2 high to B 3V3. Front-right M3 uses B7 with L/R low. Fit a 100 kΩ pull-down on each SD line. Keep bottom acoustic ports clear.

**Power for both boards**

Feed regulated 5 V through the rear barrel jack to the distribution board. Verify the plug fit, polarity, jack and lead current rating before applying power. The photographs establish mechanical dimensions only. Meter the board’s connected pad groups, then wire separate power and return branches for each S3, each amp and the pixel chain. Use conductors suitable for the branch current. Do not assume a continuous 5 V rail across the board. Start with **5 V, 4 A** as a provisional supply allowance. The initial budget is 1 A for both S3s, 1 A for both amps, 0.48 A for eight pixels and 0.15 A for peripherals (2.63 A combined). Verify peaks and voltage drop on the bench. Fit 470–1000 µF rated at least 10 V across each amp branch and 100 nF at each microphone. Observe capacitor polarity. Verify each clone's 5 V input first. Use a common ground and keep the two 3V3 outputs separate. **Flash each board by USB in isolation** with the external supply and inter-board harness disconnected to avoid backfeeding. See [Espressif's board guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp-dev-kits-en-master-esp32s3.pdf#page=9).

### Flash and test the stereo pair

For a built unit, disconnect barrel power, remove the whip, remove the eight deck screws and lift the deck clear of the SMA. Disconnect the lid harness, board feeds, signal harness and peripherals with power off. Leave the five local clock and reference jumpers in place. Both USB-C pairs face the front inside the case. Use one data plug at a time with the boards still clamped down.

Label both ESP32-S3-DevKitC-1 N16R8 boards before connecting either one. Use the same checkout for both builds. The [ESPHome CLI](https://esphome.io/guides/cli/) compiles each YAML file into firmware and writes that image over USB.

| Flash order | Target | Device name | Updates after installation |
|---|---|---|---|
| 1 · B · Microphone array | [dsp.yaml](dsp.yaml) | `britton-array` | USB only. No network credentials or Home Assistant entry. |
| 2 · A · Main controller | [stereo.yaml](stereo.yaml) | `britton-stereo` | USB or [encrypted OTA](#encrypted-updates) using `fan_api_key`. |

**Keep the repository together.** Both builds use `s3-board.yaml` and the local `components/` directory. A also includes `fan.yaml` and `frames.h`. Flashing `fan.yaml` directly selects the original ESP32 board and the wrong pins for the S3. The file under `home-assistant/` goes on the Home Assistant host.

#### Prepare the builds

Open PowerShell in the repository root. These firmware builds were verified with Python 3.12.11 and ESPHome 2026.12.2. The first build needs internet access for the ESP-IDF toolchain, dependencies and wake-word model. Skip the first two commands if the pinned version is already installed.

```powershell
python -m venv .venv
.venv/Scripts/python -m pip install esphome==2026.12.2
if (!(Test-Path secrets.yaml)) { Copy-Item secrets.example.yaml secrets.yaml }
```

Edit the ignored `secrets.yaml` beside the firmware files. Set `wifi_ssid` and `wifi_password` for a 2.4 GHz network reachable from Home Assistant. Keep A's existing `fan_api_key` when upgrading. For a new board, run the following once, paste the output into the quoted `fan_api_key` value, and keep a private backup. This key is also used when pairing with Home Assistant.

```powershell
.venv/Scripts/python -c "import secrets,base64; print(base64.b64encode(secrets.token_bytes(32)).decode())"
```

Validate and compile both targets. Stop if either build fails. If you change the secrets or sources, compile again before using `upload`.

```powershell
.venv/Scripts/esphome config dsp.yaml
.venv/Scripts/esphome config stereo.yaml
.venv/Scripts/esphome compile dsp.yaml
.venv/Scripts/esphome compile stereo.yaml
```

#### Flash B first

1. Remove external 5 V power and disconnect the inter-board harness and powered peripherals. Leave B's EN released. With power off, fit **B4 → B8** and **B5 → B9**. Without these clocks B can reboot on an I²S read timeout after a successful flash.
2. Connect only B with a USB data cable. Use the native **USB** port for firmware logs. The **UART** bridge on a dual-port board can also program it. Both YAML builds default to `USB_SERIAL_JTAG` logging, so UART may show only boot messages. Identify the new COM port with the first command below or Windows Device Manager.
3. Replace `COM7` with B's actual port and wait for a successful write and verification.

```powershell
.venv/Scripts/python -m serial.tools.list_ports
.venv/Scripts/esphome upload dsp.yaml --device COM7
```

If the port changes after reset, list ports again. To inspect B on its native USB port, run `.venv/Scripts/esphome logs dsp.yaml --device COM7` with the current port. Look for `britton-array` and PSRAM initialization. The link cannot complete while A is disconnected. Stop the log with Ctrl+C and unplug B.

#### Flash A second

Connect A alone, list ports again and substitute its port for `COM8`. A reused COM number is possible. Verify the target filename before uploading.

```powershell
.venv/Scripts/python -m serial.tools.list_ports
.venv/Scripts/esphome upload stereo.yaml --device COM8
```

Use `.venv/Scripts/esphome logs stereo.yaml --device COM8` on A's native USB port to check for `britton-stereo`, PSRAM and a Wi-Fi address. Record the address if available. Check peripheral operation after assembly. If either upload stalls at connection, close serial monitors, hold **BOOT**, tap **RESET/EN**, release **BOOT**, list the ports again and repeat the upload. Tap **RESET** after a manual download if the application does not start.

**Reconnect with all power off.** Remove USB, connect both boards, the five signal wires and common ground, the peripherals and the antenna. Check all five local audio jumpers, including B5 → B9. Apply regulated power. For network logs use `.venv/Scripts/esphome logs stereo.yaml --device britton-stereo.local`. For later A-only changes with a compatible protocol, use `.venv/Scripts/esphome run stereo.yaml --device OTA`. Repeat the isolated USB procedure for B.

### Home Assistant setup

#### Pair the main controller

1. In **Settings → Devices & services**, configure the discovered **Britton stereo** device or choose **Add integration → ESPHome**. Enter `britton-stereo.local` or A's IP address, port `6053`, and the **value** of `fan_api_key` when asked for the encryption key. [ESPHome integration guide](https://www.home-assistant.io/integrations/esphome/)
2. Assign A to its room. Confirm **Array link** is connected. Check for the **Stereo** player, **Grille**, **RF status** and the six RF buttons. B sends audio over SPI and has no separate integration.
3. The buttons and media player work through the integration. The Device Builder app, MQTT, and permission for the device to perform Home Assistant actions are unnecessary for this configuration.

#### Configure Assist and playback

1. In **Settings → Voice assistants**, select or add an assistant with a language, the **Home Assistant** conversation agent, speech-to-text and text-to-speech. Use existing providers or Home Assistant Cloud if configured. For a [fully local setup](https://www.home-assistant.io/voice_control/voice_remote_local_assistant/) on Home Assistant OS, install and start **Speech-to-Phrase** or **Whisper** plus **Piper**, finish their Wyoming discovery under **Devices & services**, then select those engines and a matching language and voice.
2. On the **Britton stereo** device page, set **Assistant** to that pipeline or choose **Preferred** if it is the default. Check **Wake word** is **Okay Nabu** where offered. A runs `micro_wake_word` locally. No server-side wake-word service is needed.
3. Start at low volume. Send a stereo channel test from Home Assistant's media browser to **Stereo**. The [speaker media player](https://esphome.io/components/media_player/speaker/) requests 48 kHz FLAC from Home Assistant, stereo for music and mono for announcements. Initial volume is 20%. A21 raises volume and A47 lowers it. Native Chromecast, AirPlay, Spotify Connect and Sendspin are not configured.

#### Optional Bedroom fan

Install this package for a single speed-controlled fan that Assist can operate. Skip it if the six RF buttons are sufficient.

1. Open A's device page and look up the entity IDs of **Fan off**, **Fan low**, **Fan medium** and **Fan high**. Use the send buttons. The **Learn** buttons start RF capture. Leave **Use learned codes** off for built-in commands.
2. In Home Assistant's configuration directory, create `packages/` and copy [home-assistant/britton.yaml](home-assistant/britton.yaml) to `packages/britton.yaml`. Keep the helper, script and template together. Edit the four entries in the script's `buttons` mapping to match your IDs. The defaults are `button.britton_stereo_fan_off`, `button.britton_stereo_fan_low`, `button.britton_stereo_fan_medium` and `button.britton_stereo_fan_high`.
3. Enable [Home Assistant packages](https://www.home-assistant.io/docs/configuration/packages/) in `configuration.yaml`. Merge the indented line under your existing `homeassistant:` key if present. Skip this edit if that directory is already included. The supplied file uses the `!include_dir_named` layout.

```yaml
homeassistant:
  packages: !include_dir_named packages
```

4. Run **Developer tools → YAML → Check configuration** and restart Home Assistant after validation succeeds. Look for **Bedroom fan** (normally `fan.bedroom_fan`). If using a different package layout, load the file only once.
5. Under **Settings → Voice assistants**, select the exposed entity count on the **Assist** card. On the **Expose** tab, [expose Bedroom fan to Assist](https://www.home-assistant.io/voice_control/voice_remote_expose_devices/) if needed. Check that learning controls are excluded. Test the fan in the UI, then say “Okay Nabu, turn on the bedroom fan” and “Okay Nabu, turn off the bedroom fan.”

| Requested speed | RF command | Reported percentage |
|---|---|---|
| Off or 0% | Fan off | 0% |
| Turn on without a speed, or 1–33% | Fan low | 33% |
| 34–66% | Fan medium | 66% |
| 67–100% | Fan high | 100% |

The fan **shows the last request**. The helper `input_select.britton_requested_speed` restores that value without transmitting on startup. Editing the helper changes only the display. Home Assistant Core 2026.12.3 calls the percentage action after turn-on for explicit percentages, so the package sends just one command and spaces queued requests by 750 ms. Manual remote use, direct button presses, learning or missed transmissions can leave the display out of sync. **Light toggle** and **Reverse** remain separate buttons.

### First tests and troubleshooting

Press the A18 Assist button and ask for the time. Repeat with “Okay Nabu”. In **Bridge status**, green means listening, violet means processing and cool white means replying. Learning and transmission take priority. Music ducks by 18 dB when listening starts. Ending the request or losing the client or array restores music and clears the voice indicators.

| Symptom | Check |
|---|---|
| A is online but the grille is orange-red | Check B power and EN, B4 → B8, B5 → B9, common ground, CS, READY and both SPI pin assignments. Both boards need revision 3. A drops the microphone after 150 ms without valid frames. Allow 500 ms of stable connectivity for **Array link** to return. |
| Neither trigger starts | Both triggers require a connected Assist client and a live array. A retries wake-word arming every three seconds when eligible. |
| Button works but wake word fails | Check the selected wake word and test in quiet. A healthy SPI link cannot detect a disconnected mic. Check B6/B7 and the three L/R straps. |
| No music or spoken reply | Test **Stereo** directly. Check volume, amp power, SD_MODE voltages and whether A can reach Home Assistant's media URL. If music works, check the assistant's TTS provider. |
| Speech fails mainly during music | Verify A6 → A1, A7 → A2 and A8 → A15. These capture both playback channels for echo cancellation. Test each speaker separately. |
| Fan speed changes in the UI only | Test a direct **Fan low** press, wait a second, then press **Fan off**. If they work, check the four package IDs. Otherwise check [RF troubleshooting](#rf-evidence-and-troubleshooting). |

### Processing and limits

[Board A](components/array_link/link.cpp) continuously drains 48 kHz stereo playback even during link loss. Each channel passes through its own [63-tap FIR history](components/array_link/reference.h) before 3:1 decimation. The FIFO holds 1,024 stereo pairs and primes at 320 pairs (20 ms). Both channels share a read cursor and fractional interpolation phase. DMA and READY timestamps estimate relative drift over consecutive one-second windows. A discontinuity invalidates both channels together.

SPI3 operates in mode 1 at 8 MHz. Every 10 ms, one [652-byte full-duplex transaction](components/array_bus/frame.h) takes 652 µs of wire time. Revision 3 carries two 160-sample planes of signed 16-bit audio at 16 kHz, left then right. A sends both references with a sample counter or marks both silent. B returns the previous processed speech block in the first plane with a zero-padded second plane and a capture block sequence. Both checksums cover the entire header and payload. A publishes only the 320 bytes of mono speech.

[Board B](components/array_dsp/processor.cpp) starts the secondary receiver first and restarts on microphone DMA loss. The [front end](components/array_dsp/frontend.h) aligns three microphones within ±2 samples, averages them and delays that signal 40 ms. Each speaker gets its own 0–79.94 ms lag search, 512-tap adaptive filter and sample history. Each search subtracts the other speaker's predicted echo so a louder channel is less likely to mask a quieter one. Both filters learn from the same remaining error, normalized by their combined energy.

When someone speaks over playback, the double-talk guard pauses adaptation. A sudden timing jump can resemble speech, so the DSP also checks the stereo prediction one sample earlier and later. It shifts both learned filters together only if the change explains at least 75% of microphone power and cuts prediction error power by at least a factor of four. For up to two seconds after a slip, the filters adapt faster around the main peaks and the gain controller avoids boosting the residual when echo dominates. Missing or discontinuous reference blocks still reset both paths.

Each delay search repositions a 32 ms filter window. Reflections beyond that window, repeated sample slips and speaker distortion can still reduce cancellation. Identical stereo channels provide only a combined path estimate until independent audio returns. Check the real-time processing budget on B with both channels active before increasing tap counts.

After generating the DSP build, run the synthetic test with a C++17 compiler, for example from a Visual Studio developer prompt.

```powershell
cl /EHsc /std:c++17 /I.esphome/build/britton-array/src /Fo.esphome/test_array.obj /Fe.esphome/test_array.exe test_array.cpp
.esphome/test_array.exe
cl /O2 /EHsc /std:c++17 /I.esphome/build/britton-array/src /Fo.esphome/test_echo.obj /Fe.esphome/test_echo.exe test_echo.cpp
.esphome/test_echo.exe
cl /O2 /EHsc /std:c++17 /I.esphome/build/britton-array/src /Fo.esphome/test_stereo.obj /Fe.esphome/test_stereo.exe test_stereo.cpp
.esphome/test_stereo.exe
cl /EHsc /std:c++17 /Fo.esphome/test_frames.obj /Fe.esphome/test_frames.exe test_frames.cpp
.esphome/test_frames.exe
```

[The timing regression](test_echo.cpp) checks both pre-gain residual power and final output against simulated microphone input during repeated sample slips at ±50 ppm. It also checks recovery after a one-sample jump in each direction and preservation of an independent near-end signal during playback. [The stereo regression](test_stereo.cpp) compares smoothed residual power before gain against a zero-reference control over the last 2.5 s of 14 s trials. It checks independent delays, clock drift, either speaker alone, identical channels and opposite polarity. With paths 40 ms apart it also requires the quieter path to be located at one quarter and one eighth of the louder path's amplitude, on either channel. Both tests are synthetic.

To exercise the fan package in an isolated Python 3.14 environment with `homeassistant==2026.12.3`, run `python test_britton_fan.py` from the repository root. It intercepts button presses locally.

### Hardware acceptance checklist

Use A's network logs during powered tests. B's diagnostics use native USB. For live B logging, first verify a power arrangement that prevents USB and the external supply from feeding the same board. Otherwise check B separately with the microphone array and clock jumpers powered from B, and use A's network counters for the assembled pair.

1. Check all six RF commands and the grille. Test range with the actual 433 MHz module before changing hardware. For poor range investigate a front end matched for the 315 MHz band and an antenna tuned near 304 MHz. Keep the carrier at 303.941 MHz.
2. Verify stereo channels and continuous playback. Compare wake detection during left-only, right-only, identical and independent stereo playback at matched levels. Trigger RF during playback and confirm the radio returns to receive before the cooldown ends.
3. Log a continuous hour with B live. A reports every ten seconds. Expect roughly 360,000 frames with no unexplained increases in gaps, bad frames, partial reads, DMA overruns, FIFO-full drops or starvation. Depth is in 16 kHz samples before consumption. Check ppm and depth during steady playback. B reports late/bad frames, reference resets, peak sample levels, microphone lags and separate L/R reference offsets in samples. Watch for restarts, a rising slow counter or max_us approaching the 10,000 µs processing budget.
4. Verify each mic by speaking close to each port separately and checking B peaks in M1/M2/M3 order. Test the three buttons, DSP reset and Home Assistant restart while music is ducked. Confirm volume and colors recover and the wake word works after reconnection.
5. Record successful wakes, misses, false triggers and transcription errors at fixed positions in quiet, then at each fan speed, then over music at several volumes. Compare the same phrases at the same distance.
6. Exercise playback, RF, Assist and full LED load together. Check supply droop, audio interference and resets. Repeat the tests after assembly and compare with the open bench.


### Stereo enclosure

[FreeCAD assembly](concept/Stereo.FCStd) · [Casting molds](concept/Casting.FCStd) · [STL and STEP archive](concept/Stereo-parts.zip) · [1:1 foam patterns](concept/Foam-templates.pdf) · [Print and assembly guide](concept/README.md) · [Generator](concept/Stereo.FCMacro)

The **244 × 148 mm** case opens from above. The deck top is 63.20 mm above the tray bottom and the installed whip reaches 110 mm. Optional feet add 2 mm. The deck carries both speakers, the three microphones and the button panel. Remove the whip and eight perimeter screws first. Both USB-C pairs face inward toward the front grille. The rear barrel jack supplies the assembled unit.

![Exploded view with removable antenna, button panel, populated deck, hood and tray](concept/exploded.png)

**Print the five gauges and cast one trial bushing first.** The CAD checks cover nominal solid geometry. Check actual screw fit, compressed foam, plunger travel, wiring, cable access and plug engagement before a full print. The [build guide](concept/README.md) covers clamp order, casting and print orientation.

### Stereo parts and dimensions

All dimensions are in **mm**. Ø indicates diameter. The middle column records caliper readings and supplied dimensions. The last column separates calculations from chosen fits and allowances. Heights are relative to the outside bottom of the tray. The optional feet add 2 to heights above the table. The tray floor is 3.00, the side walls are 2.60 and the deck skin is 3.20. The original single-board bridge has its own [parts list](#printable-enclosure). Small components without supplied measurements have no guaranteed package clearance. Inspect the real parts during the trial fit.

#### Electronics and panel hardware

| Part and quantity | Measured or supplied | Calculated dimensions and CAD choices |
|---|---|---|
| 2 × AITRIP ESP32-S3 DevKitC-1 N16R8 | PCB 56.90 × 28.09 × 1.60, antenna overhang 6.27, USB overhang 0.40. Heights including PCB 4.74 at shield and 4.87 at USB. | Total length 63.57. Shield rises 3.14 and USB rises 3.27. Direct solder, no headers. Board undersides at Z16 (A) and Z40 (B). |
| 2 × USB-C sockets per S3 | Shell depth 7.44, left and right margins 3.46 and 3.73, gap 2.93 with ports facing the viewer. | Equal widths assumed, (28.09 − 3.46 − 3.73 − 2.93) / 2 = 8.985 each, pitch 11.915. Allow one 14 × 9 × 22 plug body with 8 insertion travel and a 5 wide cable at a time. Onboard switch access gauges are Ø3.30. |
| 3 × INMP441 | PCB Ø13.95 maximum, 13.65–13.66 along the notches, 12.06 between roots, PCB 0.98, populated 2.03, centered sound port Ø0.83. | Capsule rises 1.05. Modeled footprint 3.20 × 4.40. Seat Ø14.51, deck sound hole Ø3.20. Equilateral 45 pitch gives 38.97 front-to-rear separation. |
| 2 × MAX98357A | 17.87 × 18.87 × 1.59, populated 2.93. Holes Ø2.67 and 2.64, inner gap 9.96. Edge margins 1.07, 1.15, 1.11 and 1.21. | Components rise 1.34. Hole pitch 9.96 + (2.67 + 2.64) / 2 ≈ 12.62, row about 2.48 from output edge. Direct solder. Verify M2.5 clearance on the gauge. |
| 2 × DWEII 5 W, 8 Ω speaker modules | 99.57 × 44.63 × 21.07. Recessed body spans 85.42 and 30.50. Four Ø5.64 holes per module, margins 1.49. Tabs 1.93 thick, 10.01 from front and 8.94 from back. | Calculated pitch 90.95 × 36.01 after subtracting Ø5.64 and two margins from each outer span. The 20.88 tab stack differs by 0.19 from overall depth. CAD locates tabs from the front and keeps the full 21.07 envelope. |
| 2 × moving faces per speaker | Ø36, recessed 1.00. Gap 7.49, end clearances 9.93 and 10.05, side clearances 4.22–4.29. | Pitch 36 + 7.49 = 43.49, centered on the module. Static grille clearance 1.00 + 1.60 = 2.60. Check excursion at volume. |
| 1 × CC1101 board | 28.12 × 15.20 × 0.96. Holes Ø3.31 and 3.33 with 6.32 inner gap. SMA-end edge to nearest hole edge 6.07. | Pitch 6.32 + 3.32 = **9.64**. Hole row 6.07 + 1.66 = **7.73** from SMA end. Ø5.60 posts passed the fit test. Use Ø4.60 screw heads directly against the board. Washers foul the SMA solder joints. |
| 1 × SMA, whip and harness | Flange width 6.47, thickness 1.47, barrel Ø6.24–6.26, whip Ø6.49, about 50 overall with coupling. | Model uses Ø6.26 × 9 total connector projection including flange, Ø10.6 deck access, Ø9.3 × 8 coupling envelope. Bundle allowance Ø8, 22.5 straight reach from PCB center plane, R49 bend. |
| 8 × WS2811, 5 V | Length 29.32. Lens Ø8 projects 6.59. Groove starts 12.50 from tip, Ø11.25 × 1.62 wide, lip Ø12.64. Body readings Ø12.16 and Ø12.56, shoulder Ø11.94. | Use maximum body Ø12.56. Groove center 13.31, far edge 14.12. Ø11.85 rack holes at 13 pitch in 1.20 stock give a 1.15 web and 0.42 axial play. Nominal radial clearance at the neck is 0.30 and the lip overlaps by 0.395 per side. Pixel 1 is at the right by A. |
| 3 × normally open buttons | Thread Ø6.63 × 5.64, collar Ø9.27 × 2.27, rear depth 8.40 including collar, 20.59 with lead bend. Nut 9.80 across flats × 2.07. | Ø6.90 holes at 35 pitch give 0.135 radial clearance. Nut across corners 11.32, projecting thread 5.64 − 1.65 − 2.07 = 1.92. Rear body Ø8.00 and cap Ø5.10 × 3.40 are visual allowances. |
| 1 × prewired barrel jack | Bezel Ø9.81 × 3.98. Shank 7.61 across, 8.22 behind bezel. Nut width 10.88, thickness 1.81. | Ø7.85 hole through 2.60 wall gives 0.12 radial clearance. Allow 10.88 across flats, 12.56 across corners. 3.81 body length remains past nut. The test plug seated fully. The modeled Ø2 pin and Ø5.60 opening are illustrative. |
| 1 × solderable distribution PCB | 50.82 × 38.16 × 1.59. Two Ø3.18 holes, inner gap 37.36, end margins 3.39/3.41, side margins 17.47/17.29. Four Ø2.01 corner holes, gaps 42.41 × 29.74, margins about 2.18/2.06. | Use the two centered holes at 40.54 pitch on Z10.50 supports. Corner pitches 44.42 × 31.75 remain unused. Allow 7.50 under the board. |
| 3 × electrolytics | Each Ø10.20 × 17.35 excluding leads. One 1,000 µF at DIN 1 and two 470–1,000 µF at amps, ≥10 V. | Ø11 pockets, 3.5 below the can for bent leads. Can top Z23.85. |
| Small electrical parts | 3 × 100 nF, 2 × 100 kΩ, 2 × 10 kΩ, 1 × 33 kΩ, 1 × 330 Ω. Regulated 5 V external supply, hookup wire and disconnects. | Package sizes, wire lengths, plug internals and actual cable bend radii are unmeasured. Fit at the indicated nets, keep solder and wiring out of port and lift paths. |

![Open tray showing the distribution PCB, internal USB sockets, RF carrier, capacitors and amplifier boards](concept/layout.png)

#### Mounts, seals and fasteners

![Deck underside showing the three microphone bridges, speaker fasteners and button panel](concept/underside.png)

Use one **Shore 15A silicone** kit for all [cast parts](concept/README.md#casting-the-silicone). The speaker perimeter seals, hood pads and radio stacks use 2 mm EVA tape.

| Part | Stock or free size | Installed size or calculation |
|---|---|---|
| M2.5 button-head screws | Ø4.60 × 1.58 head. Available lengths 8, 12, 16 and 20. Washers Ø6 × 0.40. | Case uses **34 × 8 and 8 × 12**, with **36 washers**. Omit washers on both radio screws and all four amplifier screws. Combined head and washer 1.98. Deck recess Ø6.50 × 2.20. |
| M2.5 heat-set inserts | Ø3.50 × 4 or × 3. The Ø3.18 test bore printed at about Ø2.90. The Ø3.38 gauge gave the best fit. | Use 42 inserts of length 4 in the enclosure. Ø3.38 CAD pilots, depths 7.60 at the radio, 5.10 at microphone bridges and 7.20 elsewhere. [Reach by location](concept/README.md#hardware-and-screw-reach). |
| 8 × 15A silicone speaker bushings | Design Ø7.60 flanges × 1.20 each, waist Ø5.50 × 1.93, bore Ø4.30. | 4.33 free → 4.00 seated. Each flange nominally 1.035 under equal load, 13.75% compression. Nominal clearance per side is 0.07 at the ear and 0.10 at the sleeve. |
| 8 × PETG compression stops | Design Ø4.10 sleeve × 4.00, Ø2.85 through, Ø7.60 × 1 flange. | 5.00 overall. Takes the washer load and limits bushing compression. |
| 3 × 15A silicone microphone rings | Design Ø7.00 / Ø3.50 × 2.00. | Target 1.70 seated (15% compression). Keep the sound port clear. |
| 6 × 15A silicone microphone pads | Design 5 × 1.30 × 1.20. | Two per board. Target 1.00 seated (16.7% compression). |
| 2 mm × 10 mm EVA tape | 4 seals, 4 hood pads and 6 radio pad layers. | Ø42.40 / Ø38.70 seals, 1.85 radial width. Seals and 6 × 4 hood pads seat at 1.60. Two 3 × 2 stacks of three layers seat at 4.80 each. |
| 4 optional 15A silicone feet | Design Ø13 × 3. | Ø13.40 × 1 pockets give 2 projection before adhesive. |
| Casting fixture hardware | Production 6 × M2.5 × 12 and trial 4 × M2.5 × 12, each with a washer. | Additional 6 + 4 inserts Ø3.50 × 4. Reuse the screws and washers between molds and for the enclosure. TestInserts takes four more inserts. Allow 56 inserts for the case, both split molds and the gauge together. |

![Rear 5 V barrel input and vents with both USB pairs inside](concept/rear.png)

#### Printed parts list

The following are nominal **print-oriented bounding dimensions**. Quantities for production and trial tooling are separate. See the [print settings](#recommended-print-settings) and [casting instructions](concept/README.md#casting-the-silicone).

| STL or STEP name | Quantity | Dimensions |
|---|---:|---|
| Tray / Deck / Controls | 1 each | 244 × 148 × 60 / 244 × 148 × 17.80 including bosses / 92 × 50 × 1.65 |
| [White inlays](#white-inlays) | 1 set of 11 | Four control pieces, four grille stripes and three microphone rings. Use the complete layout or the individual files below. |
| Carrier / Clamp / MicBridge | 1 / 8 / 3 | 22.20 × 22 × 12.52 / 8.30 × 7.20 × 2.20 / 7.20 × 28.80 × 3.20 |
| Stop | 8 | Ø7.60 × 5.00 including flange |
| Rack / Hood / Reflector | 1 each | 118 × 18 × 1.20 / 146 × 42 × 20.80 / 134 × 20 × 1.60 |
| Diffuser or DiffuserFrosted | 1 | 144 × 1.60 × 39 upright. Frosted STL recesses up to 0.10 each face. |
| BushMouldA / BushMouldB | 1 pair | 177 × 22 × 9.50 / 177 × 22 × 7.50. Twelve cavities. |
| TrialMouldA / TrialMouldB | 1 pair | 34 × 22 × 9.50 / 34 × 22 × 7.50. One cavity. |
| CorePin | 12, reuse trial pin | Ø4.30 × 20 shaft plus Ø7 × 3 grip, 23 overall |
| MicMould / FootMould | 1 each | 82 × 30 × 5 / 84 × 30 × 6 |
| TestSpeaker / TestPixels / TestInserts | 1 each | 46 × 102 × 1.60 / 64 × 18 × 1.20 / 53 × 12 × 11.92 |
| TestButtons / TestJack | 1 each | 54 × 18 × 1.65 / 54 × 2.60 × 18 |

![Open silicone molds for microphones and feet, both production halves, pins and cast bushings](concept/casting.png)

### Recommended print settings

All 43 STLs sliced successfully in Bambu Studio with these starting settings for a **Bambu Lab P1S and 0.4 mm nozzle**. Use the **Bambu Cool Plate SuperTack for the stereo deck**, smooth PEI for the white inlays and textured PEI for the remaining parts. Verify fit on your printer with the [five stereo gauges](concept/README.md#first-prints) or the [original bridge fit strip](#concealed-ws2811-lighting). Part names below match the STL filenames without the extension.

[Stereo parts and gauges](#stereo-enclosure-and-gauges) · [Deck on SuperTack](#stereo-deck-on-supertack) · [White inlays](#white-inlays) · [Casting tools and stops](#stereo-casting-tools-and-compression-stops) · [Clear diffusers](#clear-petg-diffuser-settings) · [Original RF bridge parts](#filaments-and-surface-finishes)

- Import in mm at **100% scale**. Keep the supplied orientations except for the [original bridge smooth diffuser](#printing-the-clear-diffuser). Disable auto-orient.
- Start with **0.20 mm Standard**, Classic walls, inner then outer, **4 walls, 5 top and 5 bottom layers, 25% gyroid**. The inlays, molds, pins, stops and diffusers have separate settings below.
- Use a **0.20 mm first layer at 25 mm/s** except for the white inlays. Align the seam on a hidden edge away from mating surfaces. Leave ironing and Fuzzy Skin off.
- Start with **zero XY hole and contour compensation**. The stereo pilots already account for the insert fit test. Leave supports and brims off unless listed. All brims are outside only with a **0.10 mm gap**.

| Bambu filament | Nozzle, first / rest (°C) | Bed (°C) | Outer / inner wall (mm/s) | Part fan after ramp | Aux fan |
|---|---:|---:|---:|---:|---:|
| PLA Matte Charcoal · Deck on SuperTack | 220 / 220 | 45 | 60 / 100 | 100% | Off |
| PLA Matte Charcoal · Other parts on textured PEI | 220 / 220 | 55 | 60 / 100 | 100% | 70% |
| PLA Basic Jade White · Inlays on smooth PEI | 220 / 220 | 55 | 25 / 30 | 100% | Off |
| PLA Basic Jade White · Reflectors and molds | 220 / 220 | 55 | 60 / 100 for reflectors, 30 / 50 for molds | 100% | 70% |
| PETG Basic Black | 245 / 255 | 70 | 45 / 75 normally, 25 / 40 for pins and stops | 20–40% | Off |
| PETG Translucent Clear | 250 / 245 | 70 | 40 / 50 | 10–30% | Off |

At these bed temperatures, [vent the P1S](https://wiki.bambulab.com/en/general/filament-guide-material-table) by opening the front door or lifting the top glass. With an AMS on top, leave the door ajar. Keep direct drafts off the plate.

#### Stereo enclosure and gauges

Print the gauges first, using the same filament and settings as the mating parts. Center the 244 mm tray and deck **one per plate** and check clearance to the purge line and excluded areas in Preview.

| Stereo STL | Filament | Placement and exceptions |
|---|---|---|
| `Tray` | PLA Matte | Floor down, posts up. Check bridges over the jack opening and vents. |
| `Deck` | PLA Matte | Grille face down, bosses up. Use the [SuperTack and Hilbert Curve settings](#stereo-deck-on-supertack). |
| `Controls` | PLA Matte | Flat back down, symbols up. Print one charcoal panel and fit the [white inlays](#white-inlays) separately. |
| `TestButtons` | PLA Matte | Lay flat. Test the middle Ø6.90 mm hole. |
| `TestSpeaker` | PLA Matte | Broad face down. Check the ear pattern with a trial bushing and stop. |
| `TestJack` | PLA Matte | Stand on the 54 × 2.60 mm edge with bores horizontal. Use a **4 mm brim**. Check Ø7.85 mm. |
| `TestInserts` | PLA Matte | Flat base down, posts up. Repeat in the carrier and mold profiles to verify Ø3.38 mm pilots in each material. |
| `Carrier` | PETG Basic | Flat back down, radio posts up. Check the SMA solder joints with the screw heads alone. |
| `Clamp`, `MicBridge` | PETG Basic | Lay flat with screw holes vertical. Keep the microphone opening clear. |
| `Rack`, `TestPixels` | PETG Basic | Broad face down, holes vertical. Check retention at Ø11.85 mm. |
| `Hood` | PETG Basic | Solid roof down, side walls up. Keep the cover opaque. |
| `Reflector` | PLA Basic | Lay flat and leave the white face unpolished. |
| `DiffuserFrosted` or `Diffuser` | PETG Translucent | Choose one. Both stand on the 144 × 1.60 mm edge. Use the [clear PETG settings](#clear-petg-diffuser-settings). |

#### Stereo deck on SuperTack

Apply these settings to **`Deck.stl` only**. The visible grille face touches the plate, so choose **Hilbert Curve** under **Bottom surface pattern**. Keep the separate `Controls.stl` panel face up on textured PEI.

| Bambu Studio setting | Deck value |
|---|---|
| Plate and filament | Bambu Cool Plate SuperTack, PLA Matte Charcoal. No glue or brim. |
| Nozzle and bed | 220 °C nozzle and 45 °C bed throughout |
| Initial layer | 0.20 mm high, **25 mm/s initial layer speed**, **40 mm/s initial layer infill** |
| Shell and infill | 0.20 mm Standard, 4 walls, 5 top and 5 bottom layers, 25% gyroid |
| Cooling | Part fan 100% after ramp, **auxiliary fan off**. Leave the P1S door slightly open. |
| Supports | Normal (auto), Snug, build plate only, 30° threshold, 0.20 mm top Z distance |

In Preview, check the first layer for the Hilbert pattern and the control-panel ledge for support. Block any supports inside the grille slots, microphone ports or screw bores. The P1S test slice estimated **4 h 05 min** and **105 g** of filament.

#### White inlays

**Print one layout in white PLA.** Each makes 11 separate pieces for the existing deck and control panel. The microphone symbol uses a capsule and a U-shaped stand. No filament change or enclosure reprint is needed.

| Layout | Clearance per edge | Bambu Studio project | Plain STL |
|---|---|---|---|
| `Inlays` | 0.10 mm, try first | [P1S standard](concept/Inlays-P1S.3mf) | [Standard set](concept/Inlays.stl) |
| `InlaysLoose` | 0.20 mm, for tight pockets | [P1S loose](concept/InlaysLoose-P1S.3mf) | [Loose set](concept/InlaysLoose.stl) |

![White control symbols, four grille stripes and three microphone rings shown installed and arranged for printing](concept/inlays.png)

Open the 3MF **as a project** and slice it with white PLA selected. For STL imports, keep the layout flat at 100%. Use **0.08 mm Extra Fine**, a **0.16 mm first layer** at 20 mm/s for both walls and infill, Arachne, 2 walls, 0.40 mm line widths, 5 top and bottom layers, 100% infill and 0.05 mm elephant foot compensation. Leave supports, brim and auxiliary fan off. The rings finish at layer 5 and the remaining pieces at layer 6.

| Individual STL and STEP in the [archive](concept/Stereo-parts.zip) | Quantity | Standard dimensions in mm |
|---|---:|---|
| `InlayMinus` / `InlayPlus` | 1 each | 7.80 × 1.30 / 7.80 × 7.80, both 0.56 thick |
| `InlayMicCapsule` / `InlayMicStand` | 1 each | 3.20 × 6.30 / 7.80 × 7.40, both 0.56 thick |
| `InlayStripe` | 4 | 11.80 × 1.40 × 0.56 |
| `InlayMicRing` | 3 | Ø8.40 outside, Ø6.20 inside, 0.48 thick |

These are clearance fits for light adhesive retention. [Dry-fit the pieces](concept/README.md#install-the-white-inlays) before gluing. Physical fit depends on the printed recesses. The older cyan renders show the paint-fill option.

#### Stereo casting tools and compression stops

Start from **0.12 mm Fine**. Keep the 0.20 mm first layer and four walls. For the four mold halves and two open molds, change the layer height to **0.10 mm** and use Arachne, outer wall first. Keep supports out of the cavities.

| Stereo STL | Filament | Layer (mm) | Top / bottom layers | Infill | Placement and brim |
|---|---|---:|---:|---|---|
| `TrialMouldA`, `TrialMouldB` | PLA Basic | 0.10 | 7 / 5 | 40% gyroid | Flat backs down, split faces up. No brim. |
| `BushMouldA`, `BushMouldB` | PLA Basic | 0.10 | 7 / 5 | 40% gyroid | Flat backs down, split faces up. **4 mm brim** on each long half. |
| `MicMould`, `FootMould` | PLA Basic | 0.10 | 7 / 5 | 40% gyroid | Flat backs down, open cavities up. No brim. |
| `CorePin` | PETG Basic | 0.12 | 5 / 5 | 100% zig-zag | Ø7 mm grip down, shaft vertical. **4 mm brim**. |
| `Stop` | PETG Basic | 0.12 | 5 / 5 | 100% zig-zag | Ø7.60 mm flange down, sleeve up. No brim. |

Print one pin, one stop and the trial pair before making the full set. Check the Ø4.30 mm pin for a raised seam, the stop for a clear bore and 4.00 mm sleeve length, and the mold for an open Ø1.40 mm gate and Ø0.80 mm vent. [Cast and fit one bushing](concept/README.md#speaker-bushings--15a-silicone) before printing the production halves.

#### Clear PETG diffuser settings

Use these settings for either enclosure. Choose the frosted STL for texture on both faces or the smooth STL for a plain panel.

1. [Dry Bambu PETG Translucent](https://store.bblcdn.com/15a97eb8434c419eb8c9cae9e6bbfc4d.pdf) at **65 °C for 8 hours** in a circulating-air dryer. Stand the panel on its long narrow edge with an **8 mm outer brim**.
2. Start from **0.16 mm Optimal**. Use Arachne, **2 walls**, 5 top and 3 bottom layers, and 15% cubic infill. Set the first-layer, outer and inner line widths to **0.40 mm**, outer wall acceleration to **1,000 mm/s²** and maximum volumetric speed to **6 mm³/s**.
3. Check a middle layer in Preview. Two walls from each face should fill the 1.60 mm thickness with **no sparse infill** visible through the panel. Leave the modeled texture intact and place the seam at a short end. Trim the brim flush and test the slide fit before assembly.

## Bench wiring

**Original ESP-WROOM-32 bridge only.** For the two S3 boards, use the [revision 4 pin map](#system-schematic).

Disconnect USB before wiring. Use short leads, 3.3 V logic and common ground. Use the GPIO numbers printed on the board. With the **component side facing you and SMA pointing right**, the [module drawing](Docs/cc1101-433mhz_05.png) shows the following pairs from top to bottom. Check pin 1 before connecting from underneath because the view flips.

| Outer column | ESP32 | Inner column | ESP32 |
|---|---|---|---|
| 1 GND | GND | 2 VDD | 3V3 |
| 3 GDO0 | GPIO25 | 4 CSN | GPIO27 |
| 5 SCK | GPIO18 | 6 MOSI | GPIO23 |
| 7 MISO | GPIO19 | 8 GDO2 | GPIO26 |

Fit the antenna before transmitting. Power via the ESP32 USB port. GDO2 receives pulses. GDO0 shares the transmitter pin with the ESPHome CC1101 driver so it can release the line in receive mode.

## WS2811 grille

The four 5 V bullets use **GPIO16** on this ESP-WROOM-32. With power disconnected, connect GPIO16 through a 5 V 74AHCT125 buffer and a 330 Ω series resistor near the first DIN. Tie the active-low enable for that channel to ground. Chain DOUT to DIN. Check the input end and wire markings on your string. Use a regulated 5 V supply rated for the pixels at full white, with a common ground to the USB-powered ESP32. Keep the pixel supply positive separate from the USB supply. See [Adafruit’s pixel wiring recommendations](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices). The enclosure model omits the buffer, supply and pixel leads.

In Home Assistant, **Grille** starts at 35% brightness in **Bridge status** on each boot. Select None for a solid color, Rainbow or Scan for animation, or switch the light off. Select Bridge status again to resume automatic colors. Check red, green and blue individually in solid mode. Change `channel_colors: RGB` in fan.yaml if the channels differ.

| Display | Meaning |
|---|---|
| Pulsing blue | Waiting for Wi-Fi during the first 30 seconds |
| Cyan | Online or within the initial 15-second API connection grace period |
| Red | Wi-Fi unavailable after startup or no API state subscriber after the grace period |
| Amber | Listening for an RF code |
| Random yellow glitch | Starts 80 ms before transmission, holds during the RF burst and flickers for another 60 ms afterward |
| Quick fade into one purple pulse | A 60 ms transition and 360 ms pulse return the grille to its current status. This indicates local transmission only. The fan provides no acknowledgement. |

## Install

This section flashes the original single-board bridge. For the voice satellite, follow [Flash and test the stereo pair](#flash-and-test-the-stereo-pair).

Use ESPHome 2026.12.2 as the reference version. From this directory in PowerShell, with Python installed, skip the first two lines if the local environment is already set up.

```powershell
python -m venv .venv
.venv/Scripts/python -m pip install esphome==2026.12.2
if (!(Test-Path secrets.yaml)) { Copy-Item secrets.example.yaml secrets.yaml }
```

Edit the ignored `secrets.yaml`. Supply your 2.4 GHz Wi-Fi credentials and keep the device's existing `fan_api_key`. For a **new device only**, generate a key with the following command and paste it into `fan_api_key` before building.

```powershell
python -c "import secrets,base64; print(base64.b64encode(secrets.token_bytes(32)).decode())"
```

Validate the configuration, then build and install the bridge firmware. For the stereo pair, use the [two-board commands](#flash-and-test-the-stereo-pair) instead.

```powershell
.venv/Scripts/esphome config fan.yaml
.venv/Scripts/esphome run fan.yaml
```

Use a USB data cable and select the serial port for the first flash. In Home Assistant open Settings > Devices & services > ESPHome, select the discovered bridge or add ceiling-fan-bridge.local by host or use its IP. Enter `fan_api_key` when prompted. When using Device Builder keep frames.h beside fan.yaml and merge the three secrets into its secrets file.

### Encrypted updates

`fan.yaml` and `stereo.yaml` require [encrypted ESPHome OTA](https://esphome.io/components/ota/esphome/#enabling-encryption-on-an-existing-device) using the existing API key. Board B uses USB only. Keep the key backed up.

For an existing bridge or Board A, check the running firmware's OTA log. If it reports `Encryption: offered, plaintext accepted` or `Encryption: required`, use the same API key to upload this build. If the firmware only accepts password updates, install this build over USB or follow ESPHome's two-step migration using the previous configuration and password first. Keep the old `fan_ota_password` until migration is complete. The new configuration ignores it. After the update, verify `Encryption: required` in the device log.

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

The sketch uses 303.941 MHz and [Arduino RC-Switch protocol 11](https://github.com/sui77/rc-switch/blob/master/RCSwitch.cpp) with a 332 microsecond pulse. Each press sends 12 bits most significant first followed by sync, three times. In low/high pulse units, zero is 1/2, one is 2/1 and sync is 36/1. Each frame lasts 24.236 ms. The original ESPHome bridge uses GPIO25 for TX and Board A uses GPIO4. Both request 0 dBm. The earlier sketch used GPIO2 and the library's default power.

## Optional learning

Turn **Use learned codes** on to use saved captures for all six buttons. Unlearned slots are blocked in this mode. Turn it off to return to built-in commands without erasing captures. The switch remembers its setting.

1. Confirm the handheld controls the fan. Keep DIP switches 1-4 at **off, off, on, on** as [recorded](Docs/HD_CeilingFan_Remote/remote_settings.md). Learning includes the address. Relearn after any change.
2. On the bridge device page under Configuration press **Learn Fan low**. Within 15 seconds press Low on the handheld for about half a second near the bridge. The original remote can operate the fan during learning.
3. Wait for **RF status** to show **Saved**. Test **Fan low** with the remote released. Repeat for Fan medium, Fan high, Fan off, Reverse and Light toggle. Let the blades stop before testing reverse. Wait at least one second between commands.
4. Leave power connected for at least two minutes after learning to allow deferred flash writes. Reboot and verify replay. Learning again replaces only the selected slot on a successful capture. A timeout preserves its previous contents.

The bridge ignores additional send requests during a transmission and for 500 ms afterward. The buttons represent presses. The fan supplies no state feedback. “Replay requested” cannot confirm the fan responded. Avoid automatic retries of toggle commands.

## RF evidence and troubleshooting

The [FCC report](Docs/HD_CeilingFan_Remote/test-report.pdf) for Y7ZDL4112T specifies **303.941 MHz**. Section 4.6 and the plots on PDF pages 15-18 show a 25.1 ms period and 13 marks around 320 or 640 microseconds. The metadata filename hint of 303.875 MHz is less specific than the measurements. The report contains no six-button code table.

The radio uses ASK/OOK. The following settings apply only to learned codes. During learning it averages two similar 13-mark captures, preserving the spaces. Replay sends four copies with the measured period at a requested 0 dBm. These are initial engineering choices pending hardware tests. Any matching transmitter nearby can be learned while armed. Use one remote at a time.

- If the radio fails setup, inspect 3V3, ground, CSN and SPI wiring in the USB logs.
- If learning times out, check GDO2, try different distances and repeat. For diagnosis temporarily add `dump: raw` under remote_receiver in fan.yaml, reflash and collect a short log for each key. Remove the dump after testing because noise can flood logs. Compare pulse counts and gaps with frames.h before changing the filter.
- If button presses do nothing, check GDO0 and test close to the fan. The [TI CC1101](https://www.ti.com/product/CC1101) covers 300-348 MHz. The pictured module and antenna are marketed for 433 MHz, so range and sensitivity at 303.941 MHz need checking. The carrier setting follows the handheld.
- To exercise the pulse logic on a desktop, compile test_frames.cpp with a C++17 compiler and run the executable. These synthetic tests cannot confirm the over-the-air protocol.

## Printable enclosure

![Assembled enclosure with vented cover and external antenna](enclosure/preview.png)

The upright antenna exits through the rear-left of the lid, 17 mm from the back edge. The **130 × 86 × 46 mm** body includes the raised lid detail and excludes screw heads and antenna. Allow about **97 mm overall** with the modeled antenna. USB-C exits the rear wall opposite the RF lettering, centered 104 mm from the left edge when viewed from the front. The radio slides out on its own carrier.

The preview shows an optional cyan accent. For a single-color charcoal lid, print the entire lid without a swap. To match the preview, print the lid flat and change filament after 2.4 mm, just before the raised circuit trace, antenna collar and three stripes. At 0.2 mm per layer the accent takes three layers. The front RF lettering is recessed for optional paint fill.

**Physical fit is untested.** The orange cable in the open view shows an assumed **8 mm diameter bundle**. The model allows **22.5 mm straight from the radio PCB** (including the connector) and a **49 mm centerline radius** through a quarter turn toward the front. The outside radius is 53 mm. The bend clears the closest base feature by about 1 mm. The wire fan-out after the bend is unmodeled. Check lead length, individual pin connections and strain relief before closing. Use this base and lid together.

| Part | Print | Edit |
|---|---|---|
| Base | [STL](enclosure/base.stl) | [STEP](enclosure/base.step) |
| Vented lid | [STL](enclosure/lid.stl) | [STEP](enclosure/lid.step) |
| ESP32 rear clamp | [STL](enclosure/clamp.stl) | [STEP](enclosure/clamp.step) |
| Upright carrier | [STL](enclosure/carrier.stl) | [STEP](enclosure/carrier.step) |
| CC1101 bridge | [STL](enclosure/bridge.stl) | [STEP](enclosure/bridge.step) |
| LED rack | [STL](enclosure/pixelrack.stl) | [STEP](enclosure/pixelrack.step) |
| White reflector | [STL](enclosure/reflector.stl) | [STEP](enclosure/reflector.step) |
| Clear diffuser, textured on both faces (recommended) | [Upright STL](enclosure/diffuser-frosted.stl) | [Texture generator](enclosure/frost_diffuser.py) |
| Smooth diffuser (alternative) | [STL](enclosure/diffuser.stl) | [STEP](enclosure/diffuser.step) |
| Opaque LED cover | [STL](enclosure/shade.stl) | [STEP](enclosure/shade.step) |
| Optional fit strip | [STL](enclosure/fitstrip.stl) | [STEP](enclosure/fitstrip.step) |

### Filaments and surface finishes

For the **original RF bridge**, use the [P1S temperatures, speeds and first-layer settings](#recommended-print-settings). All parts except the diffuser use **0.20 mm layers, 4 walls, 5 top and 5 bottom layers, 25% gyroid**, with supports and brims off.

| Bridge STL | Bambu filament | Placement and finish |
|---|---|---|
| `base` | PLA Matte Charcoal | Floor down, posts up. Check bridges over the USB opening and retaining lips. |
| `lid` | PLA Matte Charcoal | Flat side down, raised details up. For the optional cyan accent, swap after 2.40 mm. |
| `carrier` | PETG Basic Black | Flat back down, radio posts up. |
| `clamp`, `bridge` | PETG Basic Black | Keep the exported orientation with the feet up. Both retainers are already inverted for printing. |
| `pixelrack`, `fitstrip` | PETG Basic Black | Broad face down, holes vertical. Print the strip first using the rack settings. |
| `shade` | PETG Basic Black | Closed roof down, side walls up. Keep the cover opaque. |
| `reflector` | PLA Basic Jade White | Lay flat. Leave the reflecting face unpolished and skip foil. |
| `diffuser-frosted` or `diffuser` | PETG Translucent Clear | Use the [clear PETG settings](#clear-petg-diffuser-settings). The frosted STL is upright. **Rotate the smooth STL 90° about X** to stand it on the same long edge. |

### Printing the clear diffuser

**Choose one diffuser.** The [textured STL](enclosure/diffuser-frosted.stl) stands on its 61 × 1.6 mm edge, 40.3 mm tall. Leave **Fuzzy Skin off** for this file. Both faces already have independent random recesses up to 0.10 mm deep at about 0.30 mm spacing. The outer 3 mm at each end stay smooth for the guides. The 2.0 mm tracks allow 0.2 mm nominal clearance per face.

1. Use the [upright diffuser settings](#clear-petg-diffuser-settings) with the 8 mm brim. Check the sliced walls for gaps and confirm the texture survives slicing. Fine details may soften in print.
2. Remove the brim and check the lower edge for flare. Slide the panel into the guides without forcing it. Test the light through the grille at the default 35% brightness before fitting the lid.
3. To tune the texture in Bambu Studio instead, use the [smooth STL](enclosure/diffuser.stl). Stand it on the long narrow edge. Apply Contour fuzzy skin only to the middle 55 mm with a modifier, leaving 3 mm smooth at each end. Start at 0.10 mm thickness and 0.30 mm point distance. Check both faces in preview.

### Concealed WS2811 lighting

Four 5 V bullets face an opaque white reflector. Light passes under its lower edge to a 1.6 mm clear PETG diffuser with textured faces behind the front slits. The removable cover hides the bodies from above. The front slots are now light windows. Keep the rearward lid and side vents clear. The cyan glow in the preview is illustrative. The lid graphics are colored filament. See [WS2811 grille](#ws2811-grille) for wiring and controls.

**Print the fit strip first** in the same material and orientation as the rack. Its four openings increase from Ø11.2 to 11.4, 11.6 and 12.0 mm. Identify the largest end with calipers. Push one lens through gently until the groove seats. Pick the opening that retains it without damaging the shell. The 1.2 mm rack defaults to Ø11.4 mm for the reported 10.5–11 mm groove and roughly 12 mm shoulders. The model assumes a compressible shoulder, 29.32 mm overall length, a maximum body diameter of 12.16 mm and an estimated groove position. To change the printable rack, edit PixelHole in the macro and regenerate.

After fitting the boards and radio harness, slide the diffuser against the front wall and the opaque white reflector into the next pair of guides. Fit the four bullets to the loose rack on 13 mm centers. Lower the rack into the third pair of guides with lenses forward and the shorter margin below the holes. Route the leads downward behind the bullets, clear of the radio cable. Drop the opaque cover over the rack with the open end facing the reflector and its two notches over the guides. Check the wires clear the cover before closing. The open view omits the cover and LED wires. Check the actual lead bends and light distribution on the bench.

### Board fit

![Open case with the ESP32 in green, CC1101 in blue and removable retainers in orange](enclosure/layout.png)

| Feature | Dimensions in mm | Fit |
|---|---|---|
| ESP32 PCB | 51.49 × 25.75 × 1.49 | Two front lips, side guides and one removable rear clamp |
| USB-C socket | 9 wide × 7.40 deep × 3.27 above PCB | Flush with PCB edge, 2.25 behind outside wall. The 17 × 10 opening clears a centered 16 × 9 cable housing in CAD. |
| CC1101 PCB | 28.12 × 15.20 × 0.96 | Removable carrier with two posts and a heel near the header |
| Radio holes | About Ø3.32 | Estimated 9.65 center spacing, 7.73 from the antenna end |
| SMA | Ø6.26 barrel, Ø10.6 lid opening | Assumes the axis lies midway through the PCB thickness. Check coupling clearance before tightening. |

### Print and assemble

![Empty tray with seven brass inserts and raised board supports](enclosure/tray.png)

1. Print one of each required part at 100% in millimetres, including just one diffuser. Follow the [bridge print settings and orientations](#filaments-and-surface-finishes).
2. Check insert fit on a test piece. Heat-set seven **M2.5 brass inserts** flush, five in the empty base and two in the loose carrier and let them cool. All pilot bores are **Ø3.2 × 12 mm**. Use M2.5 machine screws with heads no wider than 5 mm and no taller than 2 mm. The printed clearance holes are Ø2.9 mm.
3. Connect the leads with pins facing down. With the RF lettering facing you, lower the ESP32 about 3 mm toward the front from its final position and slide it toward the rear under the lips. Check that the buttons and solder joints are clear. Place the clamp over the rear edge with its feet down and seat its single screw against the post.
4. Lay the carrier flat with the posts up. Seat the radio on the posts, with the header overhanging the heel and the SMA pointing away from the heel. Place the bridge feet on the mounting holes. Tighten both screws evenly, just snug. Confirm the bridge clears the components.
5. Leave the antenna off. With the SMA pointing up and the bridge facing the left wall, slide the carrier straight down both tracks until seated. Run the leads to the right and curve them toward the front as shown in orange. Check for pinched wires.
6. Install the lighting parts as described under [Concealed WS2811 lighting](#concealed-ws2811-lighting). Lower the lid over the SMA. Fit the four lid screws, then gently thread on the antenna. Check the coupling seats fully without pressing on the collar. Remove the antenna before lifting the lid.

To calculate screw reach into each insert, subtract **2.4 mm** for the lid, **4.6 mm** for the clamp or **5.46 mm** for the bridge plus PCB from the under-head screw length. Verify engagement against your inserts and avoid bottoming out.

### Edit in FreeCAD

Open [BrittonBridge.FCStd](enclosure/BrittonBridge.FCStd) and select **Dimensions**. Use **StraightReach**, **BendRadius** and **BundleDiameter** for the cable envelope. The **Upright** group holds the radio assembly. Hide it and **FitReferences** to inspect the base. The tracks and decorative features are sized for this shell. Check clearances again after editing. The lid sits beside the tray. Set its Placement X expression to zero and Z to `Dimensions.Height` to inspect the closed case.

Running [BrittonBridge.FCMacro](enclosure/BrittonBridge.FCMacro) in FreeCAD 1.1 rebuilds the default model and overwrites the nine part pairs and the optional fit strip and saved document beside the macro. Save edits separately first. The macro checks simplified component clearances, the cable bend, sampled carrier insertion positions, solid geometry and exported files. The [older generator](enclosure/model.py) produces the legacy square-corner design only.

After regenerating the smooth parts, run `python enclosure/frost_diffuser.py` from the repository root to rebuild the textured STL. It uses only the Python standard library. The FreeCAD model and STEP retain the smooth nominal envelope. The script checks the dimensions before applying the texture.

## Design history

- **Original bridge ([76dd826](https://github.com/rickeranderson/esp32-hdc-rf-fan-controller/commit/76dd826)).** Built-in DL-4112 codes made the first setup possible without learning each button. Optional learning kept a way to capture a different remote address. The original enclosure used square corners.
- **Rear connections and concealed lighting ([43f24fe](https://github.com/rickeranderson/esp32-hdc-rf-fan-controller/commit/43f24fe)).** Moving the upright antenna toward the back grouped the connections at the rear and left the front for the illuminated grille. The carrier and cable path accommodate the requested 49 mm bend radius. A separate rack, reflector and opaque cover hide the bullet bodies while letting light reach the slots. The yellow glitch and purple pulse replaced the solid transmit colors to make each command visible without implying the fan acknowledged it.
- **Clear PETG diffuser.** The initial print notes assumed a milky diffuser and suggested PETG throughout. The selected clear filament prompted texture on both faces to soften bright spots. Recessing the texture preserves the existing guide fit without changing the base. Matte charcoal PLA supplies the exterior finish, Jade White scatters reflected light and black PETG keeps the pressure-fit rack opaque. The optical result and mechanical fit still need a physical test.
- **Dual-S3 prototype.** Three microphone inputs occupy both capture peripherals on the array board. A separate SPI link leaves the main board free to play stereo audio, monitor the playback reference and run Assist alongside the existing radio. Keeping the original target lets the RF bridge remain usable while the stereo hardware is tested.
- **Stereo revision 2.** The timing review exposed a fixed echo window, stale playback buffers and incomplete disconnect cleanup. Adaptive clock matching and delay search address gradual drift, while link monitoring, session cleanup and asynchronous RF reduce service interruptions. The acoustic inserts aim to reduce mechanical coupling before software cancellation.
- **Stereo revision 3.** Preserve both playback channels through capture, clock matching and SPI so the DSP can learn each speaker path. The Home Assistant package sends one speed request per fan action and derives both state and percentage from the same helper.
- **Stereo hardware revision 4.** Three debounced buttons, direct pixel data, barrel power and internal USB access. The wiring and enclosure change together. The inter-board audio protocol stays at revision 3.
- **Revision 3 follow-up.** Tests exposed a missed quiet echo 40 ms behind the louder channel and amplified residuals after abrupt clock slips. Separating the lag searches and realigning the learned filters address both cases without changing the SPI frame or wiring. The bridge and Board A now reuse their API key for encrypted updates, removing the separate OTA password and its ESPHome warning.
