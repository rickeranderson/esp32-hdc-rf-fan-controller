# Britton stereo satellite · hardware revision 4

[Assembly](Stereo.FCStd) · [Casting tools](Casting.FCStd) · [STLs and STEPs](Stereo-parts.zip) · [Foam cutting sheet](Foam-templates.pdf) · [Parts and dimensions](../README.md#stereo-parts-and-dimensions) · [Print settings](../README.md#recommended-print-settings) · [Wiring](../README.md#system-schematic)

![Assembled enclosure with front illumination and three keys](exterior.png)

The 244 × 148 mm tray opens from above. The top surface is 63.20 mm above the tray bottom and the whip reaches 110 mm. The optional feet raise both by 2 mm. Face the illuminated grille to identify left and right. In the assembly, the origin is the outside front-left bottom corner and Y increases toward the barrel jack. All dimensions are in mm.

## First prints

The production parts use the tested Ø11.85 pixel, Ø6.90 button and Ø7.85 jack openings. The Ø3.38 insert pilot is the nominal CAD size that fit best in the printed sweep. The Ø5.60 radio posts seated correctly. The washers hit the SMA solder joints.

For a new print profile, use the five gauges with the same orientation, material and settings as the matching parts. Check insert fit separately in the tray, carrier and mold filaments. Avoid adding a second hole correction for the same undersizing. The hole sizes below run from smallest to largest.

| Gauge | Fit check |
|---|---|
| TestSpeaker | Align four Ø2.90 holes over the mounting ears using straight pins through the stops in the bushings, one corner at a time if needed. Check the 36.01 × 90.95 pattern and both Ø38.70 openings at 43.49 spacing. Check all four corners for clearance around the Ø7.60 flanges. |
| TestPixels | Ø11.45, 11.65, 11.85 and 12.05 in 1.20 stock. Try several pixels at Ø11.85. Seat the first groove 12.50 from the lens tip. Check the lip rebounds and holds without tearing. |
| TestInserts | Seat Ø3.50 × 4 inserts flush in the Ø3.38 bores. Fit the CC1101 component side down on the raised Ø5.60 posts at 9.64 pitch. Point the SMA over a long edge. Use the flat pair at 12.62 pitch for the amplifier. Use bare screw heads on both boards. |
| TestButtons | From the notched end, Ø6.85, 6.90 and 6.95 in the 1.65 panel. Check nut engagement, lead bending and full travel in the middle hole. |
| TestJack | Ø7.85, 8.00 and 8.15 in the 2.60 wall. Check the bezel seats, the nut engages and the actual mating plug inserts fully at Ø7.85. |

Print one Stop, one CorePin and the TrialMould pair next. Cast a bushing, fit it through a real ear and check the seated stack before printing the full set. Correct any fit issues in [the macro](Stereo.FCMacro) before committing to the tray and deck.

## Printing

Use the [P1S settings by part](../README.md#recommended-print-settings) with the [print quantities and bounding dimensions](../README.md#printed-parts-list). Keep the archive orientations. Center each 244 mm part on its own plate and check the bed exclusions and purge line. Keep the acoustic openings, optical tracks and bores clear.

- Print Tray, Deck and Controls in Bambu PLA Matte Charcoal. Use textured PEI for Tray and Controls. Check the jack bridge on Tray.
- Print **Deck** grille face down on the **Bambu Cool Plate SuperTack** at 45 °C with the auxiliary fan off. Use **Hilbert Curve** for the bottom surface, 25 mm/s initial layer speed and 40 mm/s initial layer infill. Follow the [deck settings](../README.md#stereo-deck-on-supertack) for support under the control-panel ledge.
- Print **Controls** as one charcoal panel with the symbols facing up. Print the [11 white inlays](../README.md#white-inlays) separately on smooth PEI. The existing deck and panel accept these parts without modification.
- Use black PETG for Carrier, Clamp, MicBridge, Rack, Hood and Stop. Keep the hood opaque. Print each stop flange down and check the bore and sleeve length.
- Use Bambu PLA Basic Jade White for Reflector and leave the broad reflecting face smooth.
- Choose one Diffuser variant in Bambu PETG Translucent Clear. Use the [upright 0.16 mm profile](../README.md#clear-petg-diffuser-settings) with an 8 mm brim. Check that the walls fill the panel in Preview. The frosted STL has texture on both broad faces and smooth ends. The smooth version also has a STEP file.
- Follow the [mold, pin and stop settings](../README.md#stereo-casting-tools-and-compression-stops). Print the PLA Basic mold halves and trays cavity up at 0.10 mm. Print the PETG Basic pins grip down and stops flange down at 0.12 mm. Inspect the seams, core surfaces and small passages before pouring.

## Hardware and screw reach

Fit all heat-set inserts flush before installing electronics. Use **42 M2.5 inserts, Ø3.50 × 4**, 34 screws of length 8, eight of length 12 and **36 washers Ø6 × 0.40**. Omit washers on the two CC1101 screws and the four amplifier screws. Reach is the length extending into the boss including any length beyond the insert. The insert provides at most 4 of engagement. The Ø3.38 pilots are 7.20 deep except at the radio (7.60) and microphones (5.10).

| Joint | Screws | Stack under head | Reach |
|---|---|---:|---:|
| Deck to tray | 8 × M2.5 × 8 | 1.00 shelf + 0.40 | 6.60 |
| S3 clamps | 8 × M2.5 × 8 | 2.20 + 0.40 | 5.40 |
| Speaker stops | 8 × M2.5 × 12 | 4.00 sleeve + 1.00 flange + 0.40 | 6.60 |
| Button panel | 4 × M2.5 × 8 | 1.65 + 0.40 | 5.95 |
| Amplifiers | 4 × M2.5 × 8 | 1.59 | 6.41 |
| Radio carrier | 2 × M2.5 × 8 | 0.96 | 7.04 |
| Distribution board | 2 × M2.5 × 8 | 1.59 + 0.40 | 6.01 |
| Mic bridges | 6 × M2.5 × 8 | 3.20 + 0.40 | 4.40 |

Check that melted material has left each blind bore clear. Stop if a screw bottoms before the stack seats. Trial fit the supplied Ø4.60 heads and washers in the Ø6.50 deck recesses.

## Casting the silicone

![Split speaker bushing mold with removable cores and open microphone and foot molds](casting.png)

Use the same **Shore 15A silicone** for the trial bushing, production bushings, microphone rings and pads, and optional feet. Follow the kit's mix ratio, working time and full cure time. Test a small batch against the printed mold surface and any release agent first.

The full production bushing and microphone molds hold about **1.5 mL** combined, or **3.1 mL** including the feet. These are net cavity volumes. Allow extra for gates, vents, mixing and transfer. You can fill the molds from one batch if you can finish within the kit's working time.

[Open Casting.FCStd](Casting.FCStd) to see the free shapes and tool layout. Both A halves start hidden to expose the cavities. Hide CastParts and RemovableCores to inspect the negatives.

### Speaker bushings · 15A silicone

1. Use TrialMouldA/B for one bushing and BushMouldA/B for twelve. Install four trial or six production Ø3.50 × 4 inserts from the mating face of A, flush in the Ø3.38 × 5.20 deep bores. Use M2.5 × 12 screws with washers through B. The nominal reach into A is 4.10.
2. Dry fit the Ø3.70 dowels into the Ø4.10 pockets. Seat each Ø4.30 core against the bottom of its channel. Leave the grip 2 above the top edge. Check that the Ø1.40 fill gate and Ø0.80 vent are clear.
3. Wet the cavity details in both halves with mixed silicone, place the pins and close the tool. Tighten the screws evenly from the center outward. Stand the tool with the grips up. Add silicone through the flared gates until it emerges at the vents. Each part takes about 0.092 mL, or 1.10 mL for twelve before waste.
4. After curing, remove the screws, separate the halves, withdraw the pins and trim flash from the flanges and bore. Inspect for voids, especially around the narrow waist. Select eight sound bushings.
5. Fit each Ø5.50 waist into a Ø5.64 ear hole with one flange on each side. Slide the rigid stop through from the screw side. The 4.33 free height compresses to 4.00 when the sleeve meets the boss. The ear is 1.93 thick, leaving 2.07 total for the two flanges. Check the speaker sits level and the stop carries the screw load.

### Microphone rings and pads · 15A silicone

1. Set MicMould on a level surface. Fill the six Ø7 / Ø3.50 × 2 ring cavities and eight 5 × 1.30 × 1.20 pad cavities with about 0.41 mL of 15A silicone in total. Scrape flush.
2. Demold after the silicone has fully cured. Remove flash from each bore and reject any torn rings. Select three rings and six pads for assembly. Keep the rest as spares.

### Optional feet · 15A silicone

FootMould makes four Ø13 × 3 discs, about 1.59 mL total. Seat them in the 1 deep recesses with a compatible adhesive after checking adhesion on scrap.

## Cutting the foam

For repeatable speaker seals, the optional [printed cutting jig](SealJig/README.md) holds the tape while you cut the arcs and ends. It uses the same seal dimensions as the paper patterns. Use the foam sheet below for the hood and radio pads with either method.

Print the [foam sheet](Foam-templates.pdf) at **100% or actual size**. Verify the 100 mm line and 20 mm square. Keep the release liner on the 2 × 10 EVA tape while cutting. Make sixteen quarter arcs. Join four arcs per seal with butt joints without stretching, gaps or overlaps. Check the four completed rings against the layout before sticking them onto the fixed rims. Leave the moving faces clear.

Cut four 6 × 4 hood pads and six 3 × 2 pieces for two three-layer radio stacks. The small circular foam patterns are backups only. Use the cast 15A silicone rings in the normal build.

## Build the tray

![Tray with electronics and internal USB access exposed](layout.png)

1. With all power disconnected, mount the CC1101 with the components against the Ø5.60 posts and header toward the S3 pair. Use two M2.5 × 8 screws with Ø4.60 heads directly against the PCB. Center the board on the posts and check both heads clear the solder before tightening. The 7.60 deep pilots leave 0.56 beyond the screw tips. Slide the carrier into the rear guides and fit the two radio foam stacks. Route the harness before installing B. The model reserves Ø8, a 22.50 straight reach from the board center plane and an R49 bend.
2. Seat the rear jack, tighten its nut and mount the distribution board on the two centerline holes. Verify pad continuity, wiring and polarity against the [revision 4 schematic](../Docs/stereo-wiring.svg). Mount both amplifiers with their speaker outputs toward the rear. Direct solder the leads. Secure the three capacitors in their pockets.
3. Fit A and B with both USB pairs facing the front grille. Turn each of the eight clamp tabs over the nearest PCB edge. Keep solder clear of the radio harness, the antenna area and the USB approach. Test one cable at a time with the lid off. Follow the [isolated flashing procedure](../README.md#flash-and-test-the-stereo-pair).
4. Slide in the clear diffuser and white reflector. Seat the eight bullets facing forward in the rack. Pixel 1 is on the right near A14. Route the string through the open back of the hood, lower the rack into the guides and fit the hood. Place the four foam pads at the deck contact points.
5. Leave service loops for the speakers, microphones and buttons. Keep wires out of the deck screw paths. Route each speaker pair to its own amplifier.

![Rear jack, ventilation and removable whip](rear.png)

## Install the white inlays

Start with the [standard P1S project](Inlays-P1S.3mf) or [standard STL](Inlays.stl). Each layout produces all 11 pieces in one color. Keep the inlays flat while removing them from the cooled plate. Install before fitting the buttons and microphone boards.

![Locations of all eleven white inlays on the deck and button panel](inlays.png)

1. Clear any support residue or loose strands from the recesses. Dry-fit each piece with tweezers. It should seat with light fingertip pressure. If a piece binds, try its counterpart from the [looser P1S project](InlaysLoose-P1S.3mf) or [looser STL](InlaysLoose.stl). Forcing a thin part can buckle it.
2. Place the short bar under minus and the cross under plus. Fit the microphone stand with its foot toward the front edge, then fit the capsule in the central recess. Keep the strip of charcoal between the two pieces visible.
3. Place one long stripe above and below each speaker grille. The symbols and stripes are 0.56 mm thick in 0.60 mm recesses. The three decorative rings are 0.48 mm thick in 0.55 mm recesses. They sit on the exterior. The cast microphone seals still go underneath the deck.
4. Use a toothpick to transfer a tiny dot of PLA-compatible adhesive to the back of each piece. For the rings, keep adhesive toward the outer edge, away from the Ø3.20 mm sound ports. Seat gently and check all three openings are clear before the adhesive sets. Let it cure before installing electronics.

## Populate and close the deck

![Underside of the populated deck with speaker stops, mic bridges and control leads](underside.png)

1. Install the buttons from below the panel and fit their nuts above. From the front, the keys are minus, Assist and plus. Check the lead bends and connect the panel harness.
2. Center one 15A silicone ring over each Ø3.20 microphone port. Place the label and sound port side of the PCB against the ring. M1 sits at rear center, M2 front left and M3 front right. Route the solder rows out the sides. Fit two 15A silicone pads per board and seat the bridge around the capsule. Tighten the bridge evenly. Check that the PCB stays flat, the ring seals all the way around and the sound path stays open.
3. Mount the speakers with leads toward the rear. Align the foam seals with the grille fields. Seat the stops and tighten the four corners of each speaker gradually in a diagonal pattern. Confirm the foam contacts the deck continuously at the target 1.60 thickness. Check diaphragm travel.
4. With the whip off, connect the harnesses, lower the deck vertically over the SMA and check for pinched wiring. Center the SMA in the Ø10.60 opening. The Ø9.30 coupling has 0.65 radial clearance when centered. Play in the guides and PCB holes can use up this gap. If the coupling rubs, reposition the carrier and board before tightening. Seat the eight perimeter screws evenly. Install the antenna and verify full coupling engagement before radio use. To open, disconnect power and remove the whip and eight screws first.

![Order of the removable deck, panel, hood and tray](exploded.png)

## Regenerate and verify

Run [Stereo.FCMacro](Stereo.FCMacro) in FreeCAD 1.1 in a working copy. It writes both FCStd files, the archive and both inlay layout STLs alongside the macro. If you change the inlays, replace the corresponding STL in each Bambu Studio project before slicing. Hide UnscrewFirst and LiftOffDeck to inspect the tray. Run `python concept/foam_templates.py` with ReportLab installed to recreate the foam PDF. Adjust the template source separately if seal sizes change. The images are separate renders.

The macro checks installed solids, modeled cable and antenna clearances, USB plug access, sampled vertical lid removal and exported files. Actual shrinkage, button travel, cable flexibility, acoustic sealing and RF performance require the hardware. Finish with the [bench acceptance list](../README.md#hardware-acceptance-checklist).
