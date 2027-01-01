# Speaker seal cutting jig

Use either jig with **2 mm thick, 10 mm wide EVA foam tape**. Each kit contains an open frame, a curved guide marked A and an end guide marked B. Four quarters make one seal. Each speaker module takes two seals, so you need 16 quarters in total.

| Bambu Studio project | Tape per load | Output per load | Loads for four seals | P1S estimate |
|---|---|---|---:|---|
| [Compact](SealJig-Trial-P1S.3mf) | 52 mm | One quarter | 16 | 1 h 07 min, 21.6 g |
| [Full](SealJig-P1S.3mf) | 160 mm | Four quarters | 4 | 2 h 15 min, 46.5 g |

**Choose one size.** Start with the compact version to test the blade and tape with less filament. The full version saves setup time and uses less tape. The two sizes have identical cutting paths at each position. The strip lengths include waste at both ends for securing the tape.

## Print and prepare

1. Open the chosen 3MF as a project and slice the single plate. The preset uses a P1S, 0.4 mm nozzle, PLA Basic, smooth PEI, 0.16 mm layers, three walls and 35% gyroid. Print at 100% with the pins and letters up. All three pieces print in one color without supports or a brim.
2. Let the plate cool. Check that both guides sit flat on the empty frame, one at a time. The small left pin locates the guide. The elongated right hole allows a little length variation. Clear stray filament and any first-layer lip before use.
3. Print the [illustrated bench guide](SealJig-guide.pdf) at actual size. Confirm the 100 mm line and both axes of the 20 mm square. The colors distinguish steps.

## Cut the first ring

1. Place the open frame on a **cutting mat** with the smaller pin on the left and the relieved edge of the tape channel toward you. The blade passes through the bottom. Secure the frame so it cannot slide.
2. Lay the tape flat, liner up, without stretching it. Anchor the outermost 4 mm of each waste end to the frame with thin masking tape. Keep the tabs clear of the slots.
3. Fit **A** with the lettering up. Secure the guide at the ends and keep fingers outside the cutting path. Try a fresh fine-point hobby blade on scrap first. The 0.90 mm slots must let the blade travel freely at full cutting depth. Stop if the blade binds, shaves plastic or flexes the thin strip between slots.
4. Cut the inner arc first, then the outer arc. Keep the blade upright, turn it with the curve and use light passes through the backing and foam. Follow each slot past the intended joint into the waste. Use the same side of each slot as a reference. Avoid levering the blade against the ends.
5. Lift A from the end scallops without moving the tape. Seat **B** in the same orientation. Cut each short diagonal through both curved cuts. Lift the guide and keep the curved piece between the cuts.
6. With the liner still on, lay four quarters on one printed circle. All four joints should meet without gaps, overlap or tension. Check a complete ring before cutting the rest. The target is **42.40 mm OD, 38.70 mm ID and 1.85 mm radial width**. Apply the quarters to the fixed rim, clear of the moving face.

If the joints miss, first check whether the tape shifted or a guide rocked during the swap. If the ring width varies, check blade play and whether you are following the same edge on both arcs. A worn guide or a binding blade can change the cut. The actual fit depends on the print, blade and foam.

## Files and checks

- [STL and STEP archive](SealJig-parts.zip) contains six parts in both formats. The three compact files in each format have a `Trial-` prefix. Pick one set.
- [FreeCAD layout](SealJig.FCStd) shows both sets side by side. [FreeCAD macro](SealJig.FCMacro) regenerates the layout and archive in its own directory. After changing the geometry, replace the parts in the corresponding 3MF and slice again.
- Both frames are 42 mm wide with a 1.92 mm deck and 4.16 mm overall height at the pins. Lengths are 90 and 198 mm. The tape channel is 10.50 mm wide. Guides are 1.60 mm thick. The slot centerlines follow radii of 19.35 and 21.20 mm. The two 45° end cuts make a 90° sector. The extra slot length lets the cuts intersect in the waste.
- The CAD checks cover guide seating, clearance to the frame, slot walls, intersections, solid STEP imports and closed STL meshes. Both 3MF projects were sliced in Bambu Studio. Physical blade clearance and the first ring still need a bench test.

[Return to the assembly guide](../README.md#cutting-the-foam)
