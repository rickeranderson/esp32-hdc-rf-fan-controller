"""Generate the dual-S3 wiring book, README pin map and bench checklist.

Run with Python 3.12+ and ReportLab. All signal assignments are in the tables
below. Header positions follow the Espressif DevKitC-1 J1/J3 tables linked
in README.md. Number each row from the antenna end, even on the solder side.
"""
import csv
from pathlib import Path
from xml.sax.saxutils import escape

from reportlab.lib.colors import HexColor
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.pdfgen.canvas import Canvas

OUT = Path(__file__).resolve().parent
W, H = 1320, 1020  # 0.6 pt per unit, US Letter landscape
INK, GRAY, RULE, LIGHT, WHITE = "#122c43", "#496075", "#ccdae3", "#f0f5f8", "#ffffff"
LINK, AUDIO, MIC, RF, KEY = "#1557a1", "#934512", "#7236a1", "#006a60", "#a32560"
V5, VA, VB, GND = "#b52b2b", "#006a60", "#7236a1", "#344554"
TITLES = ("Component-side pin map", "Power distribution", "Board link and local jumpers",
          "Stereo playback", "Microphone array", "Radio, controls and pixels", "Solder-side pin map")
HEADERS = {
    "J1": ("3V3", "3V3", "RST", 4, 5, 6, 7, 15, 16, 17, 18, 8, 3, 46, 9, 10, 11, 12, 13, 14, "5V", "GND"),
    "J3": ("GND", 43, 44, 1, 2, 42, 41, 40, 39, 38, 37, 36, 35, 0, 45, 48, 47, 21, 20, 19, "GND", "GND"),
}
PADS = {n: f"{row}-{i:02}" for row, pins in HEADERS.items()
        for i, n in enumerate(pins, 1) if isinstance(n, int)}
# A/B signal direction is relative to A. The return is a separate harness wire.
BUS = (("SCLK", 39, 12, 1, "SPI clock"), ("MOSI", 40, 11, 1, "L/R playback reference"),
       ("MISO", 41, 13, -1, "Processed speech"), ("CS", 42, 10, 1, "Select, active low"),
       ("READY", 17, 18, -1, "Ready, active high"))
CS_B = next(b for name, _, b, _, _ in BUS if name == "CS")
# Clock and data wires fan out to breakouts and also loop back locally.
PLAY = (("BCLK", 6, 1), ("LRC", 7, 2), ("DIN", 8, 15))
CLOCKS = (("SCK", 4, 8), ("WS", 5, 9))
MICS = (("M1", "Rear center", 6, "GND"), ("M2", "Front left", 6, "3V3-B"),
        ("M3", "Front right", 7, "GND"))
DATA = sorted({m[2] for m in MICS})
# CC1101 in module pin order, starting at the outer upper corner, SMA right.
RADIO = (("GND", "J3-01", 0), ("VDD", "J1-01", 1), ("GDO0", 4, 1), ("CSN", 10, 1),
         ("SCK", 12, 1), ("MOSI", 11, 1), ("MISO", 13, -1), ("GDO2", 5, -1))
KEYS = (("Left", "Volume −", 47), ("Center", "Assist", 18), ("Right", "Volume +", 21))
PIXEL = 14
AMPS = ("Left amp", "Right amp")
BRANCHES = ("Board A", "Board B", *AMPS, "Pixels 1–8")


def pin(board, n):
    """Return the board, physical pad number and signal label as one unit."""
    pad = PADS[n] if isinstance(n, int) else n
    row, i = pad.split("-")
    name = HEADERS[row][int(i) - 1]
    return f"{board}  {pad}  " + (f"GPIO{name}" if isinstance(name, int) else name)


def uses(board):
    """Build the two views from the same assignments as the circuit sheets."""
    roles = {"J1-01": ("Radio VDD", VA) if board == "A" else ("Mic supply", VB),
             "J1-21": ("5 V input", V5), "J1-22": ("Supply GND", GND),
             "J3-01": ("Radio GND" if board == "A" else "Mic GND", GND),
             "J3-22": ("Link GND", GND)}
    signals = [(a if board == "A" else b, name, LINK) for name, a, b, _, _ in BUS]
    if board == "A":
        roles["J3-21"] = ("Key GND", GND)
        signals.extend((n, f"RF {name}", RF) for name, n, _ in RADIO if isinstance(n, int))
        signals.extend((n, label, KEY) for _, label, n in KEYS)
        signals.append((PIXEL, "Pixel DIN", KEY))
        for name, src, dst in PLAY:
            signals.extend(((src, "Amp " + name, AUDIO), (dst, "Ref " + name, AUDIO)))
    else:
        for name, src, dst in CLOCKS:
            signals.extend(((src, "Mic " + name, MIC), (dst, "Copy " + name, MIC)))
        for n in DATA:
            signals.append((n, "/".join(m[0] for m in MICS if m[2] == n) + " SD", MIC))
    for n, name, color in signals:
        assert n not in (35, 36, 37) and PADS[n] not in roles, (board, n)
        roles[PADS[n]] = name, color
    return roles


# Emit the two vector formats together. Coordinates use a top-left origin.
def box(x, y, w, h, fill=WHITE, stroke=None, r=0, sw=1.5):
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" '
               f'fill="{fill}" stroke="{stroke or "none"}" stroke-width="{sw}"/>')
    pdf.setFillColor(HexColor(fill))
    if stroke:
        pdf.setStrokeColor(HexColor(stroke))
        pdf.setLineWidth(sw)
    pdf.roundRect(x, H-y-h, w, h, r, fill=1, stroke=bool(stroke))


def dot(x, y, color=INK, radius=5):
    svg.append(f'<circle cx="{x}" cy="{y}" r="{radius}" fill="{color}"/>')
    pdf.setFillColor(HexColor(color))
    pdf.circle(x, H-y, radius, fill=1, stroke=0)


def line(x, y, X, Y, c=INK, sw=2.6):
    svg.append(f'<line x1="{x}" y1="{y}" x2="{X}" y2="{Y}" stroke="{c}" stroke-width="{sw}"/>')
    pdf.setLineWidth(sw)
    pdf.setStrokeColor(HexColor(c))
    pdf.line(x, H-y, X, H-Y)


def txt(x, y, text, size=18, c=INK, bold=False, anchor="start", limit=None):
    text = str(text)
    font = "Bold" if bold else "Regular"
    if limit:
        size = min(size, round(limit / pdfmetrics.stringWidth(text, font, 1), 2))
    assert size >= 13, (text, size)
    width = pdfmetrics.stringWidth(text, font, size)
    left = x - width * {"start": 0, "middle": .5, "end": 1}[anchor]
    assert left >= 28 and left + width < W-28, (text, left, width)
    svg.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{c}" text-anchor="{anchor}" '
               f'font-weight="{700 if bold else 400}">{escape(text)}</text>')
    pdf.setFont(font, size)
    pdf.setFillColor(HexColor(c))
    pdf.drawString(left, H-y, text)


def center(x, y, text, size=18, c=INK, bold=True, limit=None):
    txt(x, y, text, size, c, bold, "middle", limit)


def right(x, y, text, size=18, c=INK, bold=True, limit=None):
    txt(x, y, text, size, c, bold, "end", limit)


def wire(x, X, y, c, direction=0, label=""):
    line(x, y, X, y, c, 3)
    if direction:
        tip = X if direction == 1 else x
        for d in (-1, 1):
            line(tip, y, tip-11*direction, y+6*d, c, 3)
    if label:
        center((x+X)/2, y-9, label, 17, c, True, X-x-13)


def resistor(x, y, value, c=INK):
    # Inline IEC resistor, drawn over the conductor.
    box(x-28, y-8, 56, 16, WHITE, c, 0, 2.7)
    center(x, y-17, value, 16, c)


def capacitor(x, top, bottom, color, polarized=False):
    mid = (top+bottom)/2
    line(x, top, x, mid-4, color)
    line(x, mid+4, x, bottom, GND)
    for y in (mid-4, mid+4):
        line(x-14, y, x+14, y, INK, 3)
    dot(x, top, color)
    dot(x, bottom, GND)
    if polarized:
        txt(x+17, mid-3, "+", 18, color, True)


def title(x, y, value, color=INK):
    txt(x, y, value, 23, color, True)


def strip(x, y, w, name, c=INK):
    box(x, y, w, 40, c, r=5)
    center(x+w/2, y+27, name, 18, WHITE, True, w-20)


def note(y, a, b, c=INK):
    box(40, y, 1240, 76, LIGHT, r=5)
    box(40, y, 6, 76, c)
    txt(62, y+29, a, 18, c, True, limit=1194)
    txt(62, y+56, b, 17, GRAY, limit=1194)


def start(page, hint):
    svg.clear()
    pdf.bookmarkPage(str(page))
    pdf.addOutlineEntry(f"{page:02}   {TITLES[page-1]}", str(page))
    pdf.setLineCap(1)
    pdf.scale(.6, .6)
    box(0, 0, W, H)
    txt(40, 47, "BRITTON    /    STEREO VOICE SATELLITE                                       WIRING    REV 04", 16, RF, True)
    right(1280, 47, f"ESP32-S3   ·   N16R8         /         {page:02}   OF   {len(TITLES):02}", 16, GRAY)
    txt(39, 92, TITLES[page-1], 38, INK, True)
    txt(41, 124, hint, 18, GRAY, limit=1238)
    line(40, 142, 1280, 142, INK, 2)
    line(40, 951, 1280, 951, RULE, 1.6)
    for i, (x, label) in enumerate(zip((40, 228, 380, 605, 767, 927, 1133),
                                       ("01   Pin map", "02   Power", "03   Link & jumpers",
                                        "04   Amps", "05   Mics", "06   RF + deck", "07   Underside")), 1):
        txt(x, 980, label, 16, RF if i == page else GRAY, i == page)
        if i == page:
            line(x, 951, x+122, 951, RF, 4)
        pdf.linkRect("", str(i), (x, 30, x+(185 if i == 3 else 139), 65), relative=1, thickness=0)


def finish():
    sheets.append("\n".join(svg))
    pdf.showPage()


def write_svg(path, drawings, name):
    height = H*len(drawings)
    groups = "\n".join(f'<g id="sheet-{i+1}" transform="translate(0 {i*H})">\n{s}\n</g>'
                       for i, s in enumerate(drawings))
    path.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{height}" '
                    f'viewBox="0 0 {W} {height}" font-family="DejaVu Sans,Arial,sans-serif" '
                    f'stroke-linecap="round" role="img" aria-labelledby="title">\n'
                    f'<title id="title">Britton stereo wiring · Rev 04 · {name}</title>\n'
                    f'{groups}\n</svg>\n', encoding="utf-8", newline="\n")


def pinmap(back=False):
    hint = ("Turn the PCB over left to right. Keep the antenna at the top and USB at the bottom. J3 is now on the left."
            if back else "Place both boards component side up. Count down from the antenna on each side. J1 is left and J3 is right.")
    start(7 if back else 1, hint)
    for x, board, name in ((40, "A", "Main controller   /   stereo.yaml"),
                           (676, "B", "Array processor   /   dsp.yaml")):
        mid = x+302
        roles = uses(board)
        txt(x, 176, board + "    " + name, 21, INK, True)
        right(x+604, 176, "UNDERSIDE" if back else "TOP VIEW", 15, KEY if back else RF)
        for i in range(22):
            if not i % 2:
                box(x, 221+27*i, 604, 27, LIGHT)
        pcb = "#304659" if back else "#133d48"
        box(mid-56, 215, 112, 600, pcb, r=6)
        box(mid-40, 187, 80, 49, pcb, r=4)
        center(mid, 209, "ANT", 16, WHITE)
        if not back:
            for j in range(4):
                k = mid-24+14*j
                line(k, 231, k, 221, "#dcb575", 2)
                line(k, 221, k+7, 221, "#dcb575", 2)
                line(k+7, 221, k+7, 231, "#dcb575", 2)
                line(k+7, 231, k+14, 231, "#dcb575", 2)
            box(mid-30, 247, 60, 131, "#c5d6dc", r=3)
            center(mid, 325, "S3", 24, INK)
        center(mid, 505, board, 43, WHITE)
        center(mid, 535, "BACK" if back else "TOP", 15, WHITE)
        for dx in (-23, 23):
            box(mid+dx-18, 790, 36, 30, "#b6c8d1", pcb, 3)
            box(mid+dx-13, 809, 26, 6, INK, r=2)
        center(mid, 780, "USB", 15, WHITE)
        for d, row in zip((-1, 1), ("J3", "J1") if back else ("J1", "J3")):
            center(mid+d*92, 208, row + " pin", 15, GRAY)
            center(mid+d*157, 208, "GPIO", 15, GRAY)
            center(mid+d*249, 208, "Wire", 15, GRAY)
            for i, n in enumerate(HEADERS[row], 1):
                y = 234.5 + 27*(i-1)
                pos = f"{row}-{i:02}"
                active = pos in roles
                caption, color = roles.get(pos, ("–", GRAY))
                if n in (35, 36, 37):
                    caption = "Memory"
                elif n in (43, 44, 19, 20):
                    caption = {43: "TX", 44: "RX", 19: "USB D−", 20: "USB D+"}[n]
                elif n == "RST" or (board == "A" and n == 9):
                    caption = "Leave free"
                code = f"GPIO{n}" if isinstance(n, int) else n
                center(mid+d*90, y+5.5, pos, 15, color, active, 60)
                center(mid+d*157, y+5.5, code, 16, color, active, 73)
                center(mid+d*249, y+5.5, caption, 16, color, active, 106)
                pad = mid+d*44
                rim = "#ffce6b" if active else "#8aa6b2"
                if i == 1:
                    box(pad-7, y-7, 14, 14, rim)
                else:
                    dot(pad, y, rim, 7)
                dot(pad, y, pcb, 3.3)
    txt(40, 846, "Bold labels and gold pads mark the wiring points. Leave gray pads free. Squares mark position 01.", 17, INK, True)
    if back:
        note(862, "Check the flip before soldering. With USB down, the lower right pair is J1-21 (5V) above J1-22 (GND).",
             "Verify the board labels and 5 V feed. Keep mounting clearances free and check adjacent pads for solder bridges.", KEY)
    else:
        note(862, "A  J3-09  GPIO39 means board A, right row, ninth pad down. GPIO39 is the firmware name.",
             "Use this 44-pad DevKitC-1 map only if your AITRIP labels match. See sheet 07 for soldering from below.", RF)
    finish()


def power():
    start(2, "Use a regulated 5 V supply. Start with a 4 A allowance and verify peaks, voltage drop, jack rating and lead capacity.")
    title(40, 180, "Five branches, each with its own return")
    right(1280, 180, "Meter the jack polarity and PCB pad groups first.", 17, V5)
    box(40, 205, 240, 428, LIGHT, RULE, 8)
    center(160, 242, "Rear jack", 23)
    center(160, 270, "5 V DC input", 17, GRAY, False)
    for x, tag, c in ((112, "+5 V", V5), (208, "GND", GND)):
        center(x, 313, tag, 18, c)
        line(x, 329, x, 371, c, 3)
        dot(x, 329, c)
    box(54, 371, 212, 239, WHITE, RULE, 4)
    center(160, 411, "Distribution", 21)
    center(160, 439, "PCB", 21)
    center(160, 487, "Common +5 V", 18, V5)
    center(160, 515, "Common GND", 18, GND)
    center(160, 558, "Bridge isolated", 16, GRAY, False)
    center(160, 580, "pad groups as needed.", 16, GRAY, False)
    for i, load in enumerate(BRANCHES):
        y = 228+i*87
        wire(280, 875, y, V5)
        wire(280, 875, y+44, GND)
        for dy, label, c in ((0, "+5 V", V5), (44, "GND", GND)):
            dot(280, y+dy, c)
            box(300, y+dy-13, 76, 26)
            center(338, y+dy+6, label, 17, c)
        if i < 2:
            center(610, y+28, f"Feed {load[-1]} directly", 17, GRAY, False)
            terminals = (pin(load[-1], "J1-21"), pin(load[-1], "J1-22"))
        else:
            capacitor(468, y, y+44, V5, True)
            value = "470–1,000" if i < 4 else "1,000"
            txt(523, y+28, f"C{i-1}   {value} µF   /   ≥10 V", 18, INK, True)
            terminals = ("VIN" if i < 4 else "+5 V at pixel 1", "GND")
        box(875, y-17, 405, 78, LIGHT, RULE, 4)
        txt(896, y+28, load, 19, INK, True)
        for j, end in enumerate(terminals):
            dot(875, y+j*44, V5 if j == 0 else GND)
            right(1260, y+j*44+6, end, 17, V5 if j == 0 else GND)
    txt(40, 664, "Place C1 and C2 at the amps and C3 at pixel 1. Connect each positive lead to +5 V and its negative lead to GND.", 17, INK, True)
    title(40, 711, "Local 3.3 V supplies")
    right(1280, 711, "Share GND. Keep 3V3-A and 3V3-B separate. Use 3.3 V logic.", 17, V5)
    for i, (board, c, loads) in enumerate((("A", VA, "CC1101 VDD  ·  pin 2"),
                                           ("B", VB, "M1–M3 VDD, M2 L/R, R1 pull-up"))):
        y = 756+60*i
        txt(42, y+6, pin(board, "J1-01"), 18, c, True)
        wire(248, 547, y, c, 1, "3V3-" + board)
        txt(565, y+6, loads, 18, c, True)
        right(1280, y+6, "Return   " + pin(board, "J3-01"), 17, GND)
    note(862, "Before applying power, check for shorts and verify the actual 5 V input on each clone. Disconnect USB.",
         "For USB flashing, disconnect barrel power, board feeds, peripherals and the A–B cable. Flash B, then A, one at a time.", V5)
    finish()


def link():
    start(3, "The A–B cable has five logic lines and a ground. Keep it short with ground alongside. SPI runs at 8 MHz in mode 1.")
    strip(40, 166, 297, "A   /   SPI3 master", LINK)
    strip(983, 166, 297, "B   /   SPI2 slave", LINK)
    center(660, 194, "Arrows show signal direction", 17, GRAY, False)
    for i, (name, a, b, direction, comment) in enumerate((*BUS, ("GND", "J3-22", "J3-22", 0, "Harness return"))):
        y = 243+i*54
        c = LINK if direction else GND
        txt(47, y+6, pin("A", a), 18, c, True)
        right(1273, y+6, pin("B", b), 18, c)
        wire(307, 1013, y, c, direction, name + "    /    " + comment)
    line(40, 538, 1280, 538, RULE, 2)
    txt(40, 576, "CS pull-up at B", 19, INK, True)
    txt(262, 576, pin("B", CS_B), 18, LINK, True)
    wire(485, 806, 570, VB)
    resistor(645, 570, "R1   10 kΩ", VB)
    txt(824, 576, pin("B", "J1-01"), 18, VB, True)
    right(1278, 576, "3V3-B", 18, VB)
    txt(40, 612, "R1 branches off CS. Keep the direct CS wire intact. READY uses A’s internal pull-down. Reserve GPIO39–42 on A for SPI.", 17, GRAY)
    for x, board, rows, c, heading in ((40, "A", PLAY, AUDIO, "A   /   Playback reference"),
                                        (680, "B", CLOCKS, MIC, "B   /   Microphone clocks")):
        strip(x, 647, 600, heading, c)
        for i, (name, src, dst) in enumerate(rows):
            y = 730+51*i
            txt(x+7, y+6, pin(board, src), 16, c, True, limit=197)
            wire(x+211, x+389, y, c, 1, name)
            right(x+593, y+6, pin(board, dst), 16, c, True, 197)
    center(980, 838, "No B data jumper. Keep the two SD nets separate.", 16, GRAY, False)
    note(862, "Solder all five short jumpers on their own boards. They stay in place during USB flashing.",
         "The same signals also feed the amps and microphones on sheets 04 and 05. Leave A J1-15 GPIO9 and B J1-03 RST / EN free.", LINK)
    finish()


def audio():
    start(4, "Board A sends 48 kHz, 16-bit stereo I²S to both MAX98357A modules. Match the breakout labels regardless of pad order.")
    strip(40, 166, 270, "A   /   Playback", AUDIO)
    strip(544, 166, 206, "Left amp", AUDIO)
    strip(783, 166, 206, "Right amp", AUDIO)
    strip(1022, 166, 258, "A   /   Local input", AUDIO)
    center(429, 193, "Common net", 17, GRAY)
    for i, (name, src, dst) in enumerate(PLAY):
        y = 248+59*i
        txt(43, y+6, pin("A", src), 18, AUDIO, True)
        wire(278, 1040, y, AUDIO, 1)
        center(420, y-10, ("Bit clock", "Word select", "Stereo data")[i], 16, AUDIO)
        for pos in (647, 886):
            dot(pos, y, AUDIO, 6)
            center(pos, y-10, name, 18, AUDIO)
        right(1278, y+6, pin("A", dst), 18, AUDIO)
    txt(41, 404, "Join all four terminals on each line. The local inputs are the same three A jumpers on sheet 03.", 17, GRAY)
    line(40, 428, 1280, 428, RULE, 2)
    for i, x in enumerate((40, 680)):
        load = AMPS[i]
        title(x, 466, load + "   /   " + ("R" if i else "L"))
        right(x+600, 466, f"5 V branch with C{i+1}   ·   sheet 02", 16, GRAY)
        for j, (tag, rail, c) in enumerate((("VIN", "+5 V", V5), ("GND", "GND", GND))):
            y = 508+39*j
            txt(x+4, y+6, rail, 18, c, True)
            wire(x+88, x+465, y, c)
            txt(x+491, y+6, tag, 18, c, True)
        y = 617
        txt(x+4, y+6, "+5 V", 18, V5, True)
        if i:
            wire(x+88, x+505, y, INK)
            resistor(x+179, y, "R2   33 kΩ")
            resistor(x+420, y, "R3   10 kΩ")
            txt(x+526, y+6, "GND", 18, GND, True)
            dot(x+300, y)
            line(x+300, y, x+300, y+30)
            center(x+300, y+52, "SD_MODE", 18, INK)
            center(x+300, 703, "Right channel    0.77–1.4 V    /    1.16 V unloaded", 17, AUDIO)
        else:
            wire(x+88, x+465, y, V5)
            txt(x+481, y+6, "SD_MODE", 18, V5, True)
            center(x+300, 669, "Tie SD_MODE directly to this amp’s VIN.", 17, INK, False)
            center(x+300, 703, "Left channel    above 1.4 V", 17, AUDIO)
        box(x, 736, 600, 100, LIGHT, RULE, 6)
        for j, polarity in enumerate(("+", "−")):
            y = 768+38*j
            txt(x+16, y+6, "OUT" + polarity, 18, AUDIO, True)
            wire(x+95, x+302, y, AUDIO)
            txt(x+318, y+6, polarity, 20, AUDIO, True)
        center(x+464, 781, "Right speaker" if i else "Left speaker", 18)
        center(x+464, 807, "8 Ω    /    5 W", 17, GRAY, False)
    note(862, "Keep each speaker across its own OUT+ and OUT−. Never ground or join the speaker negatives.",
         "Check SD_MODE to GND with each module attached. Onboard resistors affect the reading. Leave GAIN at its breakout default.", AUDIO)
    finish()


def microphones():
    start(5, "Three INMP441 breakouts share clocks and 3V3-B. Use the acoustic port positions as viewed from above, with the grille facing you.")
    strip(40, 166, 281, "B   /   I²S at 16 kHz", MIC)
    for i, (mic, position, _, _) in enumerate(MICS):
        strip(407+i*197, 166, 185, mic + "   " + position, MIC)
    strip(1010, 166, 270, "B   /   Clock copy", MIC)
    for i, (name, src, dst) in enumerate(CLOCKS):
        y = 247+54*i
        txt(43, y+6, pin("B", src), 18, MIC, True)
        wire(282, 1036, y, MIC, 1)
        for j in range(len(MICS)):
            dot(500+197*j, y, MIC)
            center(500+197*j, y-10, name, 18, MIC)
        right(1278, y+6, pin("B", dst), 18, MIC)
    for i, n in enumerate(DATA):
        y = 369+64*i
        txt(43, y+6, pin("B", n), 18, MIC, True)
        wire(282, 1194, y, MIC, -1)
        for j, (mic, _, sd, _) in enumerate(MICS):
            x = 500+j*197
            if sd == n:
                dot(x, y, MIC)
                center(x, y-10, mic+" SD", 18, MIC)
        resistor(1076, y, f"R{i+4}   100 kΩ", GND)
        right(1278, y+6, "GND", 18, GND)
    txt(40, 474, "Dots mark connections. Fit one pull-down per SD line. The two clock copies are the B jumpers on sheet 03.", 17, GRAY)
    line(40, 498, 1280, 498, RULE, 2)
    title(40, 539, "Local bypass capacitors and L/R straps")
    right(1280, 539, "Supply   " + pin("B", "J1-01") + "     /     " + pin("B", "J3-01"), 16, MIC)
    for i, (mic, position, n, strap) in enumerate(MICS):
        x = 40+421*i
        box(x, 565, 398, 270, WHITE, RULE, 6)
        strip(x, 565, 398, mic+"   /   "+position, MIC)
        for y, text, label, c in ((645, "3V3-B", "VDD", VB), (718, "GND", "GND", GND),
                                  (770, strap, "L/R", GND if strap == "GND" else VB)):
            txt(x+14, y+6, text, 17, c, True)
            wire(x+98, x+315, y, c)
            right(x+379, y+6, label, 17, c)
        capacitor(x+145, 645, 718, VB)
        txt(x+173, 688, f"C{i+4}   100 nF", 16, INK, True)
        center(x+199, 815, ("Left" if strap == "GND" else "Right") + " slot   /   SD to " + pin("B", n), 16, MIC, True, 370)
    note(862, "Place each 100 nF ceramic directly across its microphone’s VDD and GND. Keep all three bottom ports clear.",
         "M1 and M2 take opposite slots on the same wire. M3 has its own data line. B powers the mics whenever 3V3-B is live.", MIC)
    finish()


def controls():
    start(6, "Board A only. View the CC1101 component side up with its SMA connector pointing right. Check pin 1 before soldering.")
    title(40, 178, "CC1101   /   SPI2")
    right(1280, 178, "433 MHz module   ·   303.941 MHz ASK   ·   Fit the antenna before transmitting.", 17, RF)
    box(40, 201, 326, 247, LIGHT, RULE, 6)
    box(60, 219, 222, 179, "#134a49", r=6)
    box(282, 285, 58, 46, "#ba9246", r=2)
    for j in range(6):
        line(299+j*7, 284, 299+j*7, 332, "#886826", 3)
    for i in range(8):
        x, y = 90+47*(i%2), 248+40*(i//2)
        if i:
            dot(x, y, "#ffcd65", 15)
        else:
            box(x-15, y-15, 30, 30, "#ffcd65")
        center(x, y+6, i+1, 17)
    center(218, 314, "CC1101", 18, WHITE)
    center(203, 431, "Outer column 1, 3, 5, 7", 17, RF)
    for i, (label, n, direction) in enumerate(RADIO):
        x, y = 393+(i%2)*455, 230+58*(i//2)
        c = GND if i == 0 else RF
        txt(x, y+6, pin("A", n), 16, c, True, limit=199)
        wire(x+202, x+301, y, c, direction)
        txt(x+314, y+6, f"{i+1}  {label}", 17, c, True)
    txt(395, 444, "GDO0 carries TX pulses. GDO2 carries RX pulses. Pin 2 takes 3V3-A only.", 17, GRAY)
    line(40, 466, 1280, 466, RULE, 2)
    title(40, 505, "Normally open keys   /   front view")
    right(1280, 505, "Internal pull-ups   ·   20 ms debounce   ·   Press to ground", 16, KEY)
    for i, (side, action, n) in enumerate(KEYS):
        x = 40+i*421
        center(x+195, 545, side+"   /   "+action, 18, KEY)
        txt(x+4, 586, pin("A", n), 16, KEY, True, limit=190)
        wire(x+201, x+230, 580, KEY)
        dot(x+230, 580, KEY)
        line(x+230, 580, x+275, 562, KEY, 3)
        dot(x+279, 580, GND)
        wire(x+279, x+324, 580, GND)
        right(x+384, 586, "GND", 16, GND)
    txt(41, 627, "Common return   " + pin("A", "J3-21") + "     /     The center key starts Assist. There is no hardware microphone mute.", 17, GRAY)
    line(40, 651, 1280, 651, RULE, 2)
    title(40, 691, "WS2811 pixels   /   front view")
    right(1280, 691, "Start at the right beside A. Data travels left.", 17, KEY)
    for i in range(8):
        x = 765-i*99
        box(x-31, 738, 62, 59, LIGHT, KEY, 6)
        center(x, 776, i+1, 23, KEY)
        if i < 7:
            wire(x-67, x-32, 767, KEY, -1)
    wire(797, 1056, 767, KEY, -1)
    resistor(941, 767, "R6   330 Ω", KEY)
    txt(1070, 773, pin("A", PIXEL), 17, KEY, True, limit=208)
    txt(804, 752, "DIN", 16, KEY, True)
    txt(40, 831, "Leave DOUT 8 open. Wire each DOUT to the next DIN. Fit R6 at DIN 1 and keep the data lead short with GND alongside.", 17, GRAY)
    note(862, "Run +5 V and GND in parallel to all eight pixels. Fit C3 across the first power input as shown on sheet 02.",
         "Follow the string’s arrows and verify its wire order. Direct 3.3 V data worked on this string. Check for flicker under load.", KEY)
    finish()


def checklist():
    """One row per connection. Terminals repeated within a net are common."""
    rows = []

    def add(page, group, signal, first, second, detail="", via="Wire"):
        rows.append(("", page, group, signal, first, via, second, detail))

    add(2, "Input", "5 V", "Jack positive", "Distribution +5 V", "Verify polarity before wiring")
    add(2, "Input", "GND", "Jack negative", "Distribution GND", "Check distribution pad groups")
    for i, load in enumerate(BRANCHES):
        power, gnd = ("Pixel 1 +5 V", "Pixel 1 GND") if i == 4 else (load+" VIN", load+" GND")
        if i < 2:
            power, gnd = pin(load[-1], "J1-21"), pin(load[-1], "J1-22")
        add(2, load, "5 V", "Distribution +5 V", power, "Separate branch")
        add(2, load, "GND", "Distribution GND", gnd, "Separate return")
        if i >= 2:
            value = "1,000 µF" if i == 4 else "470–1,000 µF"
            add(2, load, "5 V", power, f"C{i-1} positive", value + " rated ≥10 V")
            add(2, load, "GND", gnd, f"C{i-1} negative")
    for name, a, b, direction, comment in BUS:
        ends = (pin("A", a), pin("B", b))
        add(3, "Link", name, *ends[::direction], comment)
    add(3, "Link", "GND", pin("A", "J3-22"), pin("B", "J3-22"))
    add(3, "Link", "CS pull-up", pin("B", CS_B), pin("B", "J1-01"), via="R1 · 10 kΩ")
    for board, local in (("A", PLAY), ("B", CLOCKS)):
        for name, src, dst in local:
            add(3, "Jumper "+board, name, pin(board, src), pin(board, dst), "Leave in place for flashing")
    for i, amp in enumerate(AMPS):
        for name, src, _ in PLAY:
            add(4, amp, name, pin("A", src), amp+" "+name)
        add(4, amp, "Select", amp+" VIN", amp+" SD_MODE", via="R2 · 33 kΩ" if i else "Wire")
        if i:
            add(4, amp, "Select", amp+" SD_MODE", amp+" GND", via="R3 · 10 kΩ")
        for sign in ("+", "−"):
            add(4, amp, "Speaker", amp+" OUT"+sign, amp.split()[0]+" speaker "+sign, "Isolated output")
    for i, (mic, position, sd, strap) in enumerate(MICS):
        for name, src, _ in CLOCKS:
            add(5, mic, name, pin("B", src), mic+" "+name, position)
        add(5, mic, "Data", mic+" SD", pin("B", sd))
        add(5, mic, "3V3-B", pin("B", "J1-01"), mic+" VDD")
        add(5, mic, "GND", pin("B", "J3-01"), mic+" GND")
        add(5, mic, "L/R", mic+" L/R", mic+(" VDD" if strap == "3V3-B" else " GND"))
        add(5, mic, "Bypass", mic+" VDD", mic+" GND", via=f"C{i+4} · 100 nF ceramic")
    for i, n in enumerate(DATA):
        add(5, "Mics", "SD bias", pin("B", n), pin("B", "J3-01"), via=f"R{i+4} · 100 kΩ")
    for i, (name, n, direction) in enumerate(RADIO, 1):
        ends = (pin("A", n), f"CC1101 pin {i} {name}")
        add(6, "CC1101", name, *ends[::direction or 1])
    for side, action, n in KEYS:
        add(6, side+" key", action, pin("A", n), side+" key terminal 1", "Normally open")
        add(6, side+" key", "GND", side+" key terminal 2", pin("A", "J3-21"))
    add(6, "Pixels", "Data", pin("A", PIXEL), "Pixel 1 DIN", via="R6 · 330 Ω at DIN")
    for i in range(1, 8):
        for source, dest in (("DOUT", "DIN"), ("+5 V", "+5 V"), ("GND", "GND")):
            add(6, "Pixels", dest.lstrip("+"), f"Pixel {i} {source}", f"Pixel {i+1} {dest}",
                "Verify continuity and direction", "String")
    # The map must identify every wired pad, without adding unused ones.
    for board in "AB":
        pads = {end for r in rows for end in (r[4], r[6]) if end.startswith(board+"  J")}
        assert pads == {pin(board, pad) for pad in uses(board)}, board
    with (OUT / "stereo-wiring.csv").open("w", encoding="utf-8-sig", newline="") as f:
        writer = csv.writer(f, lineterminator="\n")
        writer.writerow(("Done", "Sheet", "Group", "Signal", "Terminal 1", "Connect via", "Terminal 2", "Check"))
        writer.writerows(rows)


if __name__ == "__main__":
    pdfmetrics.registerFont(TTFont("Regular", "Vera.ttf"))
    pdfmetrics.registerFont(TTFont("Bold", "VeraBd.ttf"))
    pdf = Canvas(str(OUT / "stereo-wiring.pdf"), pagesize=(792, 612), invariant=1)
    pdf.setTitle("Britton stereo satellite | Wiring revision 4")
    pdf.setAuthor("Britton RF bridge project")
    sheets, svg = [], []
    pinmap()
    power()
    link()
    audio()
    microphones()
    controls()
    pinmap(back=True)
    assert len(sheets) == len(TITLES)
    pdf.save()
    write_svg(OUT / "stereo-pinout.svg", sheets[:1], TITLES[0])
    write_svg(OUT / "stereo-wiring.svg", sheets, "Dual ESP32-S3 schematic")
    checklist()
