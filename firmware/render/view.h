#pragma once
// The views of the pin (docs/display-spec.md). Portable: no Arduino, no allocation.
#include <cstdint>

#include "framebuffer.h"

namespace npp {

// Zones of the cover view (docs/display-spec.md, "Cover view").
constexpr int kCoverX = 0;
constexpr int kCoverY = 0;
constexpr int kCoverSize = 122;
constexpr int kTextX = 122;
constexpr int kTextY = 0;
constexpr int kTextWidth = 128;
constexpr int kTextHeight = 122;

// Draws the cover view from the two bitmaps of a bundle, in the protocol layout:
// cover 122 × 122, text 128 × 122.
void draw_cover_view(Framebuffer& frame, const uint8_t* cover, const uint8_t* text);

}  // namespace npp
