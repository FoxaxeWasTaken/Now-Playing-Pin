# Spike 0009: Driving the panel from the EN05

- Status: Done
- Needs the pin: yes
- Time box: one day (suggested)
- Feeds: [firmware.md](../firmware.md), [hardware.md](../hardware.md)

## Question

Does Seeed's display library drive the 2.13" black and white panel on the EN05, including
partial refresh, from a framebuffer the project provides?

## Why it matters

The firmware only needs one thing from the display library: push a 1-bit framebuffer to the
panel, fully or partially, then put the panel to sleep. Three points are uncertain:

- the configuration for this board with this panel is not given on the wiki;
- a forum thread reports a build failure for this combination with the older library;
- the wiki examples only show full refresh.

If the library does not do the job, a small driver for the SSD1680 controller has to be
written, and it is better to know early.

## Method

1. Build the vendor's example for this panel with the library the wiki names. Note the exact
   configuration that works.
2. Display a full-screen test bitmap from a framebuffer in the project's layout (landscape,
   250 × 122). Note the conversion needed to the panel's memory layout.
3. Try a partial refresh of the whole screen, then of one half.
4. Put the panel to sleep and wake it. Then try a partial refresh after the sleep, after the
   display supply was cut, and after a restart of the pin: a partial refresh relies on the
   previous image, which the controller may have lost.
5. If any step fails: estimate the work for a minimal SSD1680 driver from its datasheet.

## Done when

- The working configuration is written in hardware.md, or the decision to write a driver is
  recorded.
- Full refresh, partial refresh and sleep each have a yes or a no.

## Result

Run on 2026-12-04, on the desk, powered by USB.

Conditions:

- Board: EN05 with the XIAO nRF52840 Plus soldered on, and the 2.13" black and white panel
  plugged in directly.
- Bootloader, from `INFO_UF2.TXT`: UF2 Bootloader 0.9.2-29-g6a9a6a3, SoftDevice S140 7.3.0,
  Board-ID nRF52840-SeeedXiao-v1.
- Arduino core Seeeduino:nrf52 1.1.13, board `xiaonRF52840Plus`, arduino-cli 1.5.1 in WSL.
- Seeed_GFX2 v1.0.0 (commit `77fc09bee4`), cloned locally and patched as described below.
- The sketches were throwaway and are not in the repository. Each one was converted to UF2
  and copied to the board's USB drive. The images were judged by the maintainer, by eye and
  on photos.

Raw observations:

1. **Build.** The vendor's example for this panel does not compile on Linux. Four `#include`
   lines differ from the file names only by case (`XIAO_ePaper_Boards.h` for the file
   `XIAO_EPaper_Boards.h`, and the same for the board configs and the reTerminal headers).
   It compiles after adding four symbolic links with the expected names. On Windows the
   repository cannot even be checked out, because of long paths.
2. **Configuration.** The one that works is
   `display.begin<Board_XIAO_ePaper_EN05, Config_Seeed_ePaper_2inch13_BW_SSD1680>()`, then
   `setRotation(3)` for landscape. The library reports 250 × 122, and partial refresh, fast
   refresh and deep sleep as supported.
3. **Colours.** Every image comes out in negative, the vendor's example included: white
   background drawn black, black text drawn white. The library's frame buffer stores 1 for
   black, and it sends it to the controller as it is. The controller stores white as 1.
   Inverting every byte at the one point where the library writes the controller's two image
   memories (commands 0x24 and 0x26) gives the right colours. Inverting the bytes in the
   library's flip functions had no visible effect.
4. **Full refresh** of a framebuffer in the project's layout (landscape 250 × 122, 1 is
   black, leftmost pixel in the most significant bit, rows padded to a byte), drawn with
   `drawBitmap`: correct, with the inversion fix. Border, both diagonals corner to corner,
   checkerboard on the right: no mirror and no shift.
5. **Partial refresh, as the library ships it**: each new image is added on top of the
   previous ones and nothing is erased. The library never writes the previous image into the
   controller's second memory (0x26), which the partial waveform compares against. Writing
   the previous image of the refreshed window there, before the new one, about ten lines in
   `Panel_EPaper::updatePartial`, fixes it.
6. **Partial refresh of the whole screen**, with both fixes: the text is replaced cleanly.
7. **Partial refresh of the left half**: only the left half changes. A label drawn across
   the middle showed "3 left hal", without its last letter, until the next refresh.
8. **Sleep, then wake** (`panel().sleep()`, 6 to 8 s, `initFromSleep()`), then a partial
   refresh of the whole screen: correct. The letter left out at step 7 appeared, and the text
   was replaced cleanly. The final screen showed no trace of the earlier images by eye.
9. A partial refresh made right after start-up, before any full refresh, was tried once
   before the inversion was understood. Its result cannot be judged and is not counted.
10. Not tried: a partial refresh after the display supply was cut (the pin that switches it
    was not looked up), and after a restart of the pin.

Conclusion:

- **Full refresh: yes. Partial refresh: yes, whole screen and window. Sleep and wake: yes**,
  with a partial refresh working after the wake.
- All of it needs three changes to Seeed_GFX2 v1.0.0: the case of four includes, the
  inversion of the bytes sent to the controller, and writing the previous image before a
  partial refresh. The library as published does not do the job on this panel.
- The ghosting of partial refresh on real content is not judged here: that is
  [spike 0010](0010-partial-refresh-ghosting.md).

## Outcome

- [hardware.md](../hardware.md): what came in the parcel, the bootloader and how to flash, the
  working configuration.
- [firmware.md](../firmware.md), "Display driver": what the library does and does not do on
  this panel. The panel stores white as 1, now recorded as checked there and in
  [protocol.md](../protocol.md).
- Not decided: keep Seeed_GFX2 with the three changes, or write the small SSD1680 driver.
  The method's fallback is the driver. The choice is the maintainer's, and it is an ADR either
  way.
