#include "view.h"

namespace npp {

void draw_cover_view(Framebuffer& frame, const uint8_t* cover, const uint8_t* text) {
    frame.blit(kCoverX, kCoverY, cover, kCoverSize, kCoverSize);
    frame.blit(kTextX, kTextY, text, kTextWidth, kTextHeight);
}

}  // namespace npp
