# Hardware

Status: **the board and the panel were received on 2026-12-04 and drive each other
([spike 0009](spikes/0009-display-driver.md)). Nothing has been measured.** Every value
below comes from a public page or file, unless it says it was checked on the board. Each one
says where it comes from.
Anything tagged **[to verify]** must be confirmed on the real part before it is relied on.

Sources, read on 2026-11-19 unless stated:

- Seeed wiki, EN05 page (`wiki.seeedstudio.com/epaper_en05`), last updated 2026-10-20.
- Seeed product page of the panel, ref. 104990845.
- Seeed product pages of the board, ref. 100085486, and of the kit "XIAO ePaper DIY
  Kit(nRF52840) - EN05", ref. E26042002, read on 2026-11-25.
- EN05 "SCH&PCB" archive V1.11, linked from the wiki. Read once during a documentation
  review; nothing from it has been checked on a board.

## Parts

| Part | Choice | Known from the sources |
| --- | --- | --- |
| Board | Seeed XIAO ePaper Display Board EN05 (XIAO nRF52840 Plus), Seeed ref. 100085486 | 24-pin FPC connector, JST 2.0 mm battery connector, power slide switch, 3 user buttons and reset, PCB 1.2 mm thick (wiki) |
| Screen | 2.13" black and white e-paper, 122 × 250 px, Seeed ref. 104990845 | 59.2 × 29.2 × 1.00 mm, active area 48.55 × 23.70 mm, controller SSD1680, 3.2 g, 0 to 50 °C in operation **[to verify]**. The product page lists the EN05 as a compatible board, and the wiki lists this panel as supported |
| Battery | 3.7 V LiPo with protection. **Not chosen yet** | See "Battery" below |
| Mount | Badge magnet with 3 neodymium magnets (about 45 × 13 mm) | See [safety.md](safety.md) |

A four-colour 2.13" panel with the same resolution exists and is listed as supported. The
project uses the black and white one: it refreshes faster and supports partial refresh.

## Board

| Item | Value | Source |
| --- | --- | --- |
| PCB outline | 25.00 × 52.16 mm **[to verify]** | PCB file. The buttons stick out beyond this outline |
| Mounting holes | 4 holes, 2.5 mm **[to verify]** | PCB file |
| Component side | All components on one face **[to verify]** | PCB file |
| Board dimensions on the wiki | Not given | Wiki |
| Sold with | The XIAO nRF52840 Plus comes soldered on the board, and a 24-pin FFC extension cable is in the box. The product page also lists a 24-pin adapter, not looked for | Checked on the parcel, 2026-12-04. The adapter: "Part List" of the board's product page |
| Bootloader | UF2 Bootloader 0.9.2-29-g6a9a6a3, SoftDevice S140 7.3.0, Board-ID nRF52840-SeeedXiao-v1. Pressing reset twice quickly shows a USB drive; copying a UF2 file to it flashes the board | `INFO_UF2.TXT` on that drive, 2026-12-04 |
| Charging | "Built-in charging IC" | Wiki. The chip and the charge current are not given |
| NFC | "Onboard NFC interface" | Wiki. No antenna is described |

Two points from the schematic, read during the review and not confirmed **[to verify]**:

- Charging seems to be done by the XIAO module itself. Its documented charge current is
  50 mA by default and 100 mA when selected. Either is acceptable for a cell of 100 mAh or
  more.
- The NFC lines seem to come out on two pads, with no antenna on the board. NFC (V2) would
  then need an external coil.

## Buttons

| Button | Pin | Level | Source |
| --- | --- | --- | --- |
| KEY1 | D1 | Active low | Wiki |
| KEY2 | D2 | Active low | Wiki |
| KEY3 | D9 | Active low | Wiki |

Read on the wiki, **[to verify]** on the board.

Position, from the PCB file **[to verify]**: the reset button and KEY1 are on one long edge;
KEY2, KEY3 and the power switch are on the opposite edge. KEY1 faces KEY3 and the reset
button faces KEY2, so squeezing the pin to press one button can press the one opposite.

The board's power switch cuts the battery.

Other signals exist on the schematic and are not recorded here yet: the switched supply of
the display and the battery measurement. Their pins are read from the schematic when the
firmware needs them.

## Toolchain

- Arduino core: "Seeed nRF52 Boards". Board: "Seeed XIAO nRF52840 Plus".
- Display library: the wiki builds its EN05 examples on **Seeed_GFX2**.
- Configuration that works for this board with the 2.13" panel, checked on the board:
  `begin<Board_XIAO_ePaper_EN05, Config_Seeed_ePaper_2inch13_BW_SSD1680>()`, then
  `setRotation(3)` for landscape. Seeed_GFX2 v1.0.0 needs three changes to drive it
  correctly: see "Display driver" in [firmware.md](firmware.md). The firmware uses its own
  driver instead ([ADR-0017](adr/0017-own-ssd1680-driver.md)).
- A UF2 file is made from the compiled hex with the core's `uf2conv.py`, family
  `0xADA52840`, start address `0x27000`.

## Battery

Not chosen. Criteria:

- Built-in protection circuit.
- Thickness: about 3 mm, to keep the case near 14 mm ([enclosure.md](enclosure.md)).
- Capacity: about 250 mAh. A cell of roughly 20 × 50 × 3 mm is the kind to look for.
- Connector: many small cells come with a 1.25 mm connector, not the board's 2.0 mm one, and
  the polarity of these connectors is not standardised. On the board, pin 1 would be the
  positive **[to verify with a multimeter before plugging anything]**.
- Wires long enough to reach the connector once folded in the case.
- Bought from a seller that provides the transport and safety documents of the cell.

## Cost

| Part | Price | Source |
| --- | --- | --- |
| Board | €8.99 | Paid, 2026-11-26 |
| Panel | €5.26 | Paid, 2026-11-26 |
| Shipping, and the PayPal fee | €9.52 and €0.59 | Paid, 2026-11-26 |
| Battery, magnet clip, filament | Unknown | |
| Instrument that measures microamperes, if not already owned | Unknown | |

## Order

Ordered on 2026-11-26 from the Seeed online store (`seeedstudio.com`), as the "XIAO ePaper DIY
Kit(nRF52840) - EN05": one board and one panel, €24.36 in all.

- The panel ref. 104990845 is supported by the EN05: stated on both the wiki and the product
  page.
- No spare panel. One is ordered if the first one breaks.
- Not ordered yet: a test battery (any protected cell of 100 mAh or more with the board's
  connector, see "Battery") and an instrument that measures microamperes.

## To check on reception

- [x] What is in the parcel: the XIAO module is soldered on, the extension cable is there.
- [ ] Whether the 24-pin adapter is in the parcel.
- [ ] Battery connector polarity with a multimeter, before plugging any battery.
- [ ] Board and panel dimensions with calipers, including the height of the tallest
      components. They feed the enclosure parameters.
- [ ] Which face of the board the panel sits on, and the direction of the FPC fold.
- [ ] Position of the USB-C port, the battery connector and the direction its wires leave.
- [ ] Button positions and active level.
- [ ] Whether holding a button at start-up puts the bootloader in an update mode.
- [ ] The charge current. The XIAO documentation gives 50 or 100 mA, either of which suits a
      cell of 100 mAh or more.
- [ ] Whether the board charges with the power switch off.
- [ ] Where the BLE antenna sits, whether there is an NFC antenna, and the radio range with
      a battery lying over the antenna.
- [ ] Idle current of the board ([spike 0008](spikes/0008-board-idle-current.md)).
