"""Regenerate the revision 4 pin schematic with Python's standard library."""
from pathlib import Path
from xml.sax.saxutils import escape

INK = "#132d45"
MUTED = "#476179"
RF = "#006962"
AUDIO = "#344fa8"
MIC = "#703697"
SW = "#a34317"
PAPER = "#f1f5f8"
WHITE = "#ffffff"
svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="1680" height="1600" '
       'viewBox="0 0 1680 1600" role="img" aria-labelledby="title desc">',
       '<title id="title">Britton • Dual ESP32-S3 wiring • Revision 4</title>',
       '<desc id="desc">Pin-level interconnect for the main controller, array processor, '
       'radio, stereo amplifiers, microphones, grille, controls and power. '
       'Read the accompanying README before applying power.</desc>']


def rect(x, y, w, h, color, radius=0, stroke="none"):
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{radius}" '
               f'fill="{color}" stroke="{stroke}" stroke-width="2"/>')


def label(x, y, value, color=INK, size=19, bold=False, anchor="start"):
    svg.append(f'<text x="{x}" y="{y}" fill="{color}" font-size="{size}" '
               f'font-family="Arial, Liberation Sans, sans-serif" text-anchor="{anchor}" '
               f'font-weight="{700 if bold else 400}">{escape(str(value))}</text>')


def rule(x, y, end, color, width=2):
    svg.append(f'<path d="M{x} {y}H{end}" stroke="{color}" stroke-width="{width}"/>')


def card(x, y, w, h, name, color):
    rect(x, y, w, h, WHITE, 9, color)
    rect(x, y, w, 51, color, 8)
    rect(x, y+40, w, 11, color)
    label(x+18, y+34, name, WHITE, 21, True)


def lines(x, y, texts, dy=30, color=INK, size=18):
    for i, text in enumerate(texts):
        label(x, y+i*dy, text, color, size)


def wire(x, end, y, src, net, dest, color, reverse=False):
    """Pins are inside the two devices. The arrow points at the input."""
    label(x-17, y+7, src, color, 19, True, "end")
    label(end+17, y+7, dest, color, 19, True)
    mid = (x+end)/2
    label(mid, y-9, net, color, 17, True, "middle")
    rule(x, y, end, color, 2.5)
    tip, dx = (x, 12) if reverse else (end, -12)
    svg.append(f'<path d="M{tip} {y}l{dx} -6v12Z" fill="{color}"/>')


rect(0, 0, 1680, 1600, PAPER)
rect(0, 0, 1680, 121, INK)
label(38, 55, "Britton   /   Stereo voice satellite", WHITE, 38, True)
label(1640, 49, "WIRING    /    REV 04     •     2 × ESP32-S3 N16R8", "#87e1d3", 21, True, "end")
label(40, 92, "A and B identify boards. Numbers are GPIOs. Match named nets across panels. All grounds are common. Never join the two 3V3 rails.", WHITE, 20)
card(36, 152, 246, 392, "CC1101   /   RF", RF)
card(434, 152, 270, 668, "A    Main controller", INK)
card(976, 152, 270, 668, "B    Array processor", INK)
card(1398, 152, 246, 392, "3 × INMP441", MIC)
for i, (pin, net, gpio) in enumerate([
    ("SCK", "SPI2 clock", 12), ("MOSI", "Data in", 11), ("MISO", "Data out", 13),
    ("CSN", "Select", 10), ("GDO0", "TX", 4), ("GDO2", "RX", 5)
]):
    wire(282, 434, 244+43*i, pin, net, gpio, RF, pin not in ("MISO", "GDO2"))
lines(54, 496, ["3V3-A  /  GND", "303.941 MHz   •   ASK"], 28, RF)

for i, (a, net, b) in enumerate([
    (39, "SCLK", 12), (40, "MOSI   /   stereo ref", 11), (41, "MISO   /   speech", 13),
    (42, "CS   /   active low", 10), (17, "READY   /   high", 18), ("GND", "Common return", "GND")
]):
    y = 244+43*i
    if a == "GND":
        rule(704, y, 976, INK)
        label(840, y-9, net, INK, 17, True, "middle")
        label(687, y+7, a, INK, 19, True, "end")
        label(993, y+7, b, INK, 19, True)
    else:
        wire(704, 976, y, a, net, b, INK, a in (41, 17))

for i, (gpio, net, dest) in enumerate([
    (4, "BCLK", "All SCK"), (5, "WS", "All WS"), (6, "Data 0", "M1 + M2 SD"), (7, "Data 1", "M3 SD")
]):
    wire(1246, 1398, 244+43*i, gpio, net, dest, MIC, gpio in (6, 7))
label(1416, 408, "L/R straps", MIC, 18, True)
lines(1416, 437, ["M1 rear → GND", "M2 front L → 3V3-B", "M3 front R → GND", "VDD = 3V3-B"], 28, MIC)
label(451, 503, "SPI3 master   /   Wi-Fi", INK, 18, True)
label(451, 530, "A17 internal pull-down", MUTED, 18)
label(993, 503, "SPI2 slave   /   USB only", INK, 18, True)
label(993, 530, "B10 via 10 kΩ to 3V3-B", MUTED, 18)

card(36, 570, 246, 250, "2 × MAX98357A", AUDIO)
for i, (dest, net, gpio) in enumerate([("Both BCLK","Clock",6), ("Both LRC","WS",7), ("Both DIN","L + R",8)]):
    wire(282, 434, 658+43*i, dest, net, gpio, AUDIO, True)
label(54, 791, "5 V  /  GND", AUDIO, 18, True)
label(451, 593, "I²S playback taps", AUDIO, 19, True)
lines(518, 664, ["A6    →   A1", "A7    →   A2", "A8    →   A15"], 43, AUDIO, 20)
label(451, 793, "Fit all three jumpers", AUDIO, 18, True)
label(993, 593, "I²S clock jumpers", MIC, 19, True)
lines(993, 632, ["B4   →   B8      BCLK", "B5   →   B9      WS"], 34, MIC, 19)
label(993, 716, "SD pull-downs", MIC, 19, True)
lines(993, 753, ["B6 via 100 kΩ to GND", "B7 via 100 kΩ to GND"], 34, MIC)
card(1398, 570, 246, 250, "Array geometry", MIC)
lines(1416, 655, ["Rear M1 is the timing", "reference. M2 and M3", "sit at the front.", "45 mm triangle", "Keep bottom ports", "clear of adhesive."], 29, MIC)
for y, title, detail in [(512, "8 MHz   /   mode 1","652 bytes every 10 ms"),
                         (611,"A → B   /   16 kHz","160 samples per side"),
                         (710,"B → A   /   16 kHz","160 mono samples")]:
    label(840, y, title, INK, 19, True, "middle")
    label(840, y+30, detail, MUTED, 18, False, "middle")
    rule(738, y+55, 942, "#c4d2de")
label(840, 800, "Home Assistant ↔ A only", INK, 18, True, "middle")

card(36, 855, 516, 350, "01    Stereo outputs   /   48 kHz", AUDIO)
label(55, 944, "Left amp     SD_MODE → 5 V", AUDIO, 20, True)
label(55, 980, "Right amp     SD_MODE at divider junction", AUDIO, 19, True)
rule(99, 1027, 474, AUDIO, 3)
for x, text in [(134, "33 kΩ"), (338, "10 kΩ")]:
    rect(x, 1011, 99, 32, WHITE, 0, AUDIO)
    label(x+50, 1033, text, AUDIO, 17, True, "middle")
svg.append(f'<circle cx="286" cy="1027" r="6" fill="{AUDIO}"/>')
label(55, 1034, "5 V", AUDIO, 19, True)
label(480, 1034, "GND", AUDIO, 18, True)
label(285, 1061, "SD", AUDIO, 16, True, "middle")
lines(55, 1090, ["Check SD with module fitted. Left > 1.4 V.", "Right 0.77–1.4 V. One 8 Ω speaker per amp.",
                 "Wire each speaker across its own OUT+ and OUT−.", "Keep all speaker terminals isolated from GND."], 30)
card(582, 855, 516, 350, "02    Grille   /   8 × WS2811", RF)
label(602, 944, "A14   →   330 Ω   →   DIN 1", RF, 19, True)
label(602, 984, "3.3 V data     •     5 V pixel supply", RF, 19, True)
rule(630, 1026, 1050, RF, 3)
for i in range(8):
    x = 633+i*59
    rect(x-19, 1007, 38, 38, RF, 8)
    label(x, 1032, i+1, WHITE, 18, True, "middle")
lines(602, 1070, ["WS2811   •   DOUT to next DIN, 5 V in parallel.",
                   "Fit the resistor close to the first input.",
                   "Keep data short and run GND alongside it.",
                   "Check for flicker during RF and audio tests."], 34)
card(1128, 855, 516, 350, "03    Controls   /   internal pull-ups", SW)
label(1148, 943, "Normally open   •   one contact to GND", SW, 19, True)
for i, row in enumerate([("Left", "Volume −", "A47"), ("Centre", "Assist", "A18"), ("Right", "Volume +", "A21")]):
    for x, text in zip([1148, 1306, 1516], row):
        label(x, 984+i*35, text, SW if x==1516 else INK, 19, x==1516)
rule(1148, 1075, 1624, "#decbbf")
lines(1148, 1109, ["Momentary buttons with 20 ms debounce.",
                   "Leave A9 and B EN free. Keep B5 → B9.",
                   "Microphones stay powered while B is on."], 32)

card(36, 1239, 1608, 270, "04    Power distribution     /     Regulated 5 V, 4 A provisional budget     •     Common GND", INK)
for x, title, details in [
    (56, "5 V jack → distribution PCB", ["A and B via verified 5 V inputs", "Left amp and right amp", "Eight-pixel chain", "Separate high-current returns"]),
    (433, "Local rails", ["3V3-A → CC1101 VDD", "3V3-B → M1, M2, M3 VDD", "3.3 V logic on both S3 boards", "Fit antenna before RF use"]),
    (828, "Across supply and GND", ["Each amp   470–1000 µF / 10 V", "Pixel 1   1000 µF / 10 V", "Each mic   100 nF", "Observe capacitor polarity"]),
    (1227, "Isolate before USB flashing", ["Unplug jack, feeds and harness.", "B first   /   dsp.yaml", "A second   /   stereo.yaml", "Reconnect only with power off."])
]:
    label(x, 1330, title, INK, 20, True)
    lines(x, 1372, details, 34)
    if x>56:
        svg.append(f'<path d="M{x-21} 1314v168" stroke="#c4d2de" stroke-width="2"/>')
label(38, 1560, "BRITTON     /     ESPHome      •      Verify breakout labels, supply inputs and channel selection before use.", INK, 18, True)
label(1642, 1560, "BENCH PROTOTYPE     /     REV 04", MUTED, 17, True, "end")
svg.append("</svg>")
Path(__file__).with_name("stereo-wiring.svg").write_text("\n".join(svg)+"\n", encoding="utf-8", newline="\n")
