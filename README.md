# Britton RF bridge and stereo voice satellite

Control a Home Decorators Collection Britton 52-inch LED fan (box item 1005 823 667) from Home Assistant using ESPHome and a CC1101. All six DL-4112 commands from fancontroller-esp32-2.ino are built in. No initial learning is required.

## Choose the hardware first

| Build | Firmware | Hardware and status |
|---|---|---|
| RF bridge | [fan.yaml](fan.yaml) | Original ESP-WROOM-32, four pixels and [printable enclosure](#printable-enclosure) |
| Stereo prototype | [stereo.yaml](stereo.yaml) on A and [dsp.yaml](dsp.yaml) on B | Two ESP32-S3 N16R8 boards, eight pixels, three microphones, two amps and speakers. Bench validation pending. |

**Update both S3 boards together.** Revision 3 changes the SPI frame size and tags. Update both boards before reconnecting the harness. A mixed pair will stay offline. The pin map is unchanged. The original RF bridge remains independent.

**These pin maps differ.** The [original bench wiring](#bench-wiring), four-pixel notes and printable parts below apply only to the original bridge. Both builds share the RF commands, learning behavior and yellow glitch followed by a purple pulse.

## Dual-S3 stereo prototype

![Stereo concept with three microphone ports, mute slider, two speaker grilles and eight concealed pixels](concept/exterior.png)

Board A runs ESPHome, Home Assistant Assist, local **Okay Nabu** detection, the stereo media player, controls, LEDs and CC1101. Board B is a dedicated audio processor with no configured radio or network stack. It runs an ESPHome external component on ESP-IDF. Both targets share [the S3 board configuration](s3-board.yaml) and require 16 MB flash and 8 MB octal PSRAM.

### System schematic

[Open the full-size vector schematic](Docs/stereo-wiring.svg) to zoom in. A and B identify different boards. Numbers refer to GPIO labels, not header positions.

![Pin-level wiring for both S3 boards, microphones, RF, amplifiers, speakers, pixels, switches and supply](Docs/stereo-wiring.svg)

| Signal | Main A | Array B | Direction |
|---|---:|---:|---|
| SCLK | 39 | 12 | A → B |
| MOSI, L/R playback references | 40 | 11 | A → B |
| MISO, processed speech | 41 | 13 | B → A |
| CS, active low | 42 | 10 | A → B, 10 kΩ pull-up to B 3V3 |
| Ready | 17 | 18 | B → A, active high |
| Common return | GND | GND | Shared with all peripherals |

Keep the SPI wiring short and route ground alongside it. Reserve A39–42 for the link instead of external JTAG. Leave GPIO35–37 free for octal memory. Check the actual breakout labels before wiring.

**Main board A**

- Radio on SPI2. Connect SCK/MOSI/MISO/CSN to 12/11/13/10, GDO0 to 4 and GDO2 to 5. Use A 3V3 and common GND. Fit the antenna before transmitting.
- Both MAX98357A modules share BCLK 6, LRC 7 and DIN 8. Add three physical jumpers **6 → 1, 7 → 2, 8 → 15** on A. They let the second I²S receiver sample the actual stereo output for echo reduction. Verify the modules use standard I²S.
- On the left amp connect SD_MODE to 5 V. On the right start with 39 kΩ from 5 V to SD_MODE and 10 kΩ from SD_MODE to ground. Measure with the module connected. Right selection needs 0.77–1.4 V and left needs above 1.4 V. Check onboard pull resistors. Each 8 Ω speaker connects only across its own OUT+ and OUT−. **Never ground or join speaker negatives.** See the [MAX98357A guide](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp?view=all).
- Drive eight 5 V WS2811s from A14 through one enabled 74AHCT125 gate and 330 Ω near DIN. Use the [pixel supply precautions](https://learn.adafruit.com/adafruit-neopixel-uberguide/best-practices). Keep RMT allocation at 96 symbols for the strip so RF receive and transmit can coexist.
- Momentary switches to ground on 18 (Assist), 21 (volume up), 47 (volume down). Use a maintained DPDT for privacy. In **live**, ground A9 and leave B EN open. In **mute**, open A9 and ground B EN. Use separate poles. A9 has a pull-up, so a disconnected switch leaves voice disabled. The switch stops capture by holding the DSP in reset. It does not disconnect microphone power.

**Array board B**

- Feed all three [INMP441s](https://invensense.tdk.com/wp-content/uploads/2015/02/INMP441.pdf) from B 3V3 and common GND. Connect B4 to all SCK pins and B5 to all WS pins. Add two physical jumpers **4 → 8 and 5 → 9** on B. These clock the second receiver from the first.
- Rear M1 and front-left M2 share SD on B6. Strap M1 L/R low and M2 high to B 3V3. Front-right M3 uses B7 with L/R low. Fit a 100 kΩ pull-down on each SD line. Keep bottom acoustic ports clear.
- Power the assembled prototype from one regulated 5 V supply with separate branches to each board, amp, LED string and buffer. Start with **5 V, 4 A** as a provisional supply allowance. The initial budget is 1 A for both S3s, 1 A for both amps, 0.48 A for eight pixels and 0.15 A for peripherals (2.63 A combined). Verify peaks and voltage drop on the bench. Fit 470–1000 µF rated at least 10 V across each amp branch and 100 nF at each microphone. Observe capacitor polarity. Verify each clone's 5 V input first. Use a common ground and keep the two 3V3 outputs separate. **Flash each board by USB in isolation** with the external supply and inter-board harness disconnected to avoid backfeeding. See [Espressif's board guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp-dev-kits-en-master-esp32s3.pdf).

### Flash and test the stereo pair

Use the [installation instructions](#install) for the Python environment and secrets. Substitute these targets for fan.yaml. Run the commands from the repository root. The DSP board needs no secrets and uses USB for updates.

```powershell
.venv/Scripts/esphome compile dsp.yaml
.venv/Scripts/esphome compile stereo.yaml
# Connect B alone with EN released
.venv/Scripts/esphome run dsp.yaml
# Disconnect B, then connect A alone
.venv/Scripts/esphome run stereo.yaml
```

1. Verify PSRAM and flash sizes in the logs. Disconnect USB, wire the pair unpowered and start in live mode. Add **britton-stereo.local** in Home Assistant with the configured API key and select an Assist pipeline with speech recognition and speech synthesis.
2. Check **Array link**. It requires consecutive valid frames. **Mic privacy** should turn on and the link should drop when muted. Unmute and allow B to reboot. If the link stays down, check B EN, the clock jumpers, CS, READY and ground. A valid link alone cannot detect a disconnected microphone.
3. Press Assist, then test “Okay Nabu” from the front and both sides. In Bridge status mode green indicates listening, violet processing and cool white the response phase. Dim red means muted and orange-red indicates a missing link while Wi-Fi is up. Learning and transmission take priority.
4. Start at low volume and play a left/right test through **Stereo** in Home Assistant. Its two FLAC pipelines feed a 48 kHz stereo mixer. Music ducks by 18 dB during Assist. This is a Home Assistant media player. Native Chromecast, AirPlay, Spotify Connect and Sendspin are not configured.
5. Repeat speech tests with the fan and then music running. Compare false activations, missed words and dropouts at several volumes. Check RF transmission and learning during playback. Board A uses asynchronous RMT. The original bridge keeps blocking output. Both wait for completion before starting the 500 ms cooldown. Test the power rail under simultaneous audio and LED load before enclosing the boards.

### Voice recovery and optional fan entity

Both the wake word and the Assist key require an unmuted, connected Assist client and a live array. A stops reporting the microphone as running after 150 ms without consecutive valid frames. The link sensor waits 500 ms before coming back on. Disconnecting either side of a voice session stops listening, clears the grille phase and restores music volume. A retries wake-word arming if a reconnect races session cleanup.

For natural speed requests, install [the Home Assistant package](home-assistant/britton.yaml) on the Home Assistant host. With packages enabled, put it under the configured packages directory, for example `config/packages/britton.yaml` when `packages: !include_dir_named packages` is under `homeassistant:`. Replace any previous copy, check the four IDs in the script’s `buttons` mapping against your device registry, validate configuration, restart Home Assistant and expose **Bedroom fan** to Assist. Keep all three sections together. If merging by hand, merge the helper, script and template into their respective sections. See [Home Assistant template fans](https://www.home-assistant.io/integrations/template/#fan).

The fan displays the last requested speed. The package stores that request in `input_select.britton_requested_speed` and restores it without pressing buttons on startup. Control the fan through **Bedroom fan**. Editing the helper only changes the displayed state. A plain turn-on requests low. For an explicit percentage, Home Assistant Core 2026.12.3 runs the percentage action after its turn-on action, so only the percentage action sends the request. Zero maps to off, 1–33% to low (33%), 34–66% to medium (66%) and 67–100% to high (100%). The shared script spaces requests by 750 ms to accommodate the bridge cooldown. RF delivery is unconfirmed. Manual remote use, direct button presses, learning or missed transmissions can leave the display out of sync. Light toggle and reverse remain separate buttons.

### Processing and limits

[Board A](components/array_link/link.cpp) continuously drains 48 kHz stereo playback even during mute or link loss. Each channel passes through its own [63-tap FIR history](components/array_link/reference.h) before 3:1 decimation. The FIFO holds 1,024 stereo pairs and primes at 320 pairs (20 ms). Both channels share a read cursor and fractional interpolation phase. DMA and READY timestamps estimate relative drift over consecutive one-second windows. A discontinuity invalidates both channels together.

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

1. Check all six RF commands and the grille. Test range with the actual 433 MHz module before changing hardware. For poor range investigate a front end matched for the 315 MHz band and an antenna tuned near 304 MHz. Keep the carrier at 303.941 MHz.
2. Verify stereo channels and continuous playback. Compare wake detection during left-only, right-only, identical and independent stereo playback at matched levels. Trigger RF during playback and confirm the radio returns to receive before the cooldown ends.
3. Log a continuous hour with B live. A reports every ten seconds. Expect roughly 360,000 frames with no unexplained increases in gaps, bad frames, partial reads, DMA overruns, FIFO-full drops or starvation. Depth is in 16 kHz samples before consumption. Check ppm and depth during steady playback. B reports late/bad frames, reference resets, peak sample levels, microphone lags and separate L/R reference offsets in samples. Watch for restarts, a rising slow counter or max_us approaching the 10,000 µs processing budget.
4. Verify each mic by speaking close to each port separately and checking B peaks in M1/M2/M3 order. Test mute, DSP reset and Home Assistant restart while music is ducked. Confirm volume and colors recover and the wake word works after reconnection.
5. Record successful wakes, misses, false triggers and transcription errors at fixed positions in quiet, then at each fan speed, then over music at several volumes. Compare the same phrases at the same distance.
6. Exercise playback, RF, Assist and full LED load together. Check supply droop, audio interference and resets. Repeat the tests after assembly and compare with the open bench.


### Stereo enclosure study

![Second processor in blue above the orange RF bend and main S3 in green](concept/layout.png)

[FreeCAD model](concept/Stereo.FCStd) · [Generator](concept/Stereo.FCMacro). The 242 × 130 mm concept retains the 49 mm RF bend, raises the DSP above it, exposes four rear USB openings and places the microphones on a 45 mm triangle. The lid reaches 66 mm at the controls and the antenna reaches 116 mm. The cyan rings and trim illustrate appearance. Only the front pixels are driven. Board and speaker sizes are estimates. The model checks solid overlaps and reserves 30 × 15 × 25 mm ahead of A's antenna. Separate closed-back speaker cups use perimeter seals, foam baffles, compliant pads and wire seals. Each mic has a port gasket, slotted seat and retaining ring. The orange parts represent compliant inserts. The rear inlet, distribution block and open wiring channels reserve routing space. Confirm fasteners, lead exits, gasket compression, antenna position, switches, buffer, wiring and mounts against physical parts. Check that neither speaker radiator is obstructed. **Do not print this as a finished enclosure.**


## Bench wiring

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

The sketch uses 303.941 MHz and [Arduino RC-Switch protocol 11](https://github.com/sui77/rc-switch/blob/master/RCSwitch.cpp) with a 332 microsecond pulse. Each press sends 12 bits most significant first followed by sync, three times. In low/high pulse units, zero is 1/2, one is 2/1 and sync is 36/1. Each frame lasts 24.236 ms. ESPHome retains GPIO25 for TX instead of the sketch's GPIO2 and requests 0 dBm. The sketch left power at the library default.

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

| Parts | Bambu filament | Finish |
|---|---|---|
| Base and lid | PLA Matte Charcoal | Keep the mating surfaces smooth |
| Reflector | PLA Basic Jade White | Leave as printed to scatter light. Skip foil and polishing. |
| Diffuser | PETG Translucent Clear | Texture both broad faces as described below |
| LED rack and fit strip | PETG Basic Black | Use identical settings to test the pressure fit |
| LED cover, carrier, clamp and bridge | PETG Basic Black suggested | Opaque cover and smooth mechanical interfaces |

### Printing the clear diffuser

**Choose one diffuser.** The [textured STL](enclosure/diffuser-frosted.stl) stands on its 61 × 1.6 mm edge, 40.3 mm tall. Leave **Fuzzy Skin off** for this file. Both faces already have independent random recesses up to 0.10 mm deep at about 0.30 mm spacing. The outer 3 mm at each end stay smooth for the guides. The 2.0 mm tracks allow 0.2 mm nominal clearance per face.

1. Keep the part upright. Start with 0.16 mm layers, 100% rectilinear infill, a 6 mm brim and ironing off. Check the sliced walls for gaps and confirm the texture survives slicing. Fine details may soften in print.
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

1. Print one of each required part at 100% in millimetres, including just one diffuser. The carrier prints back down and both retainers print upside down. Use the filament table above. Start with 0.2 mm layers and four walls except for the diffuser. Check bridging over the USB opening and the short retaining lips in your slicer.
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
- **Revision 3 follow-up.** Tests exposed a missed quiet echo 40 ms behind the louder channel and amplified residuals after abrupt clock slips. Separating the lag searches and realigning the learned filters address both cases without changing the SPI frame or wiring. The bridge and Board A now reuse their API key for encrypted updates, removing the separate OTA password and its ESPHome warning.
