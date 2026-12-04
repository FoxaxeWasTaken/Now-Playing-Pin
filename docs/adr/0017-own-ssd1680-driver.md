# ADR-0017: Our own SSD1680 driver rather than Seeed_GFX2

- Status: Accepted
- Date: 2026-12-04
- Related: [spike 0009](../spikes/0009-display-driver.md), [firmware.md](../firmware.md),
  [hardware.md](../hardware.md), [ADR-0008](0008-portable-renderer-and-simulator.md),
  [ADR-0014](0014-arduino-seeed-nrf52-core.md)

## Context

- The firmware needs four things from the display: push a 1-bit framebuffer, refresh it
  fully or partially, and put the panel to deep sleep. Everything that is drawn comes from
  the portable renderer ([ADR-0008](0008-portable-renderer-and-simulator.md)), so a drawing
  library is not needed.
- Spike 0009 showed that Seeed_GFX2 v1.0.0, the library the Seeed wiki names for the EN05,
  does this on the 2.13" panel only with three changes: four `#include` lines with the wrong
  case (no build on Linux, where CI runs), bytes sent to the controller not inverted (every
  image in negative), and no previous image written before a partial refresh (images pile
  up). Its repository cannot be checked out on Windows, because of long paths.
- The same spike showed which controller commands give the right result: image memories 0x24
  (new) and 0x26 (previous), update control 0x22, then 0x20. The panel stores white as 1.

## Decision

The sketch drives the SSD1680 with a small driver written in this repository, from the
controller's datasheet, and does not use Seeed_GFX2.

## Alternatives

- **Keep Seeed_GFX2 with the three changes.** Set aside: the changes would live in a fork or
  a patch applied at build time, to carry over at each library update. The library brings a
  drawing layer and many panels the pin does not use, and the spike found three defects in
  the part it does use.
- Report the defects to Seeed and wait for a fixed release: not evaluated as an option on its
  own, because nothing says when a release would come.

## Consequences

- The driver is code to write and maintain: SPI, the controller's start-up sequence, the two
  image memories, the refresh modes, sleep. The work is not estimated yet.
- What is sent to the panel is fully known and in one place: the layout conversion and the
  inversion happen once, in the same pass ([firmware.md](../firmware.md), "Display driver").
- The pin numbers (SPI, busy, reset, data/command, display power) are needed. They are read
  from the board's schematic or from the library's board definition, and are
  **[to verify]** on the board until the driver runs.
- Partial refresh after the display supply is cut, or after a restart, was not tried in
  spike 0009. The driver starts with a full refresh after start-up until it is.
- No effect on consumption is expected, since the same controller commands are sent. Deep
  sleep of the panel stays a requirement ([power.md](../power.md)).
