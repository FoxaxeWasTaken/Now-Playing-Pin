#include "framebuffer.h"

namespace npp {

namespace {

constexpr size_t kRowBytes = row_bytes(kScreenWidth);

bool inside(int x, int y) { return x >= 0 && x < kScreenWidth && y >= 0 && y < kScreenHeight; }

}  // namespace

void Framebuffer::clear() {
    for (uint8_t& b : bits_) b = 0;
}

void Framebuffer::set(int x, int y, bool black) {
    if (!inside(x, y)) return;
    uint8_t& b = bits_[kRowBytes * y + x / 8];
    const uint8_t mask = static_cast<uint8_t>(0x80 >> (x % 8));
    b = black ? static_cast<uint8_t>(b | mask) : static_cast<uint8_t>(b & ~mask);
}

bool Framebuffer::get(int x, int y) const {
    return inside(x, y) && (bits_[kRowBytes * y + x / 8] & (0x80 >> (x % 8)));
}

// shortcut: one pixel at a time, about 15,000 per cover view; copy whole bytes if it shows
// up in the refresh time on the pin.
void Framebuffer::blit(int x, int y, const uint8_t* image, int width, int height) {
    const size_t stride = row_bytes(width);
    for (int row = 0; row < height; ++row) {
        for (int col = 0; col < width; ++col) {
            const bool black = image[stride * row + col / 8] & (0x80 >> (col % 8));
            set(x + col, y + row, black);
        }
    }
}

}  // namespace npp
