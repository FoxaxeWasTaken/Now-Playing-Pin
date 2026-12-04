#pragma once
// The 1-bit framebuffer of the screen in landscape (docs/display-spec.md, "Screen"), in the
// image layout of the protocol: 1 is black, rows padded to a byte, leftmost pixel in the most
// significant bit. Portable: no Arduino, no allocation.
#include <cstddef>
#include <cstdint>

namespace npp {

constexpr int kScreenWidth = 250;
constexpr int kScreenHeight = 122;

// Bytes per row of an image `width` pixels wide.
constexpr size_t row_bytes(int width) { return static_cast<size_t>(width + 7) / 8; }

class Framebuffer {
   public:
    static constexpr size_t kSize = row_bytes(kScreenWidth) * kScreenHeight;

    void clear();  // all white
    // Outside the screen, set does nothing and get returns white.
    void set(int x, int y, bool black);
    bool get(int x, int y) const;
    // Copies a width × height image in the protocol layout with its top left corner at (x, y).
    // What falls outside the screen is cut.
    void blit(int x, int y, const uint8_t* image, int width, int height);

    const uint8_t* bytes() const { return bits_; }

   private:
    uint8_t bits_[kSize] = {};
};

}  // namespace npp
