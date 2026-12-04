// Unit tests of the framebuffer and of the cover view (docs/testing.md, level 1 "Framebuffer").
#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

#include "framebuffer.h"
#include "view.h"

using namespace npp;

namespace {

// An image in the protocol layout, all white.
std::vector<uint8_t> blank(int width, int height) {
    return std::vector<uint8_t>(row_bytes(width) * height, 0);
}

void put(std::vector<uint8_t>& image, int width, int x, int y) {
    image[row_bytes(width) * y + x / 8] |= static_cast<uint8_t>(0x80 >> (x % 8));
}

int black_pixels(const Framebuffer& frame) {
    int count = 0;
    for (int y = 0; y < kScreenHeight; ++y) {
        for (int x = 0; x < kScreenWidth; ++x) count += frame.get(x, y) ? 1 : 0;
    }
    return count;
}

}  // namespace

TEST_CASE("the framebuffer is the landscape screen, in the protocol layout") {
    CHECK(kScreenWidth == 250);
    CHECK(kScreenHeight == 122);
    CHECK(Framebuffer::kSize == 32 * 122);
    Framebuffer frame;
    CHECK(black_pixels(frame) == 0);
}

TEST_CASE("pixel set and get") {
    Framebuffer frame;
    frame.set(0, 0, true);
    frame.set(249, 121, true);
    frame.set(9, 1, true);
    CHECK(frame.get(0, 0));
    CHECK(frame.get(249, 121));
    CHECK(frame.get(9, 1));
    CHECK_FALSE(frame.get(1, 0));
    CHECK(black_pixels(frame) == 3);
    // 1 is black, leftmost pixel in the most significant bit, 32 bytes per row.
    CHECK(frame.bytes()[0] == 0x80);
    CHECK(frame.bytes()[32 + 1] == 0x40);
    frame.set(9, 1, false);
    CHECK_FALSE(frame.get(9, 1));
    frame.clear();
    CHECK(black_pixels(frame) == 0);
}

TEST_CASE("outside the screen, set does nothing and get is white") {
    Framebuffer frame;
    for (int x : {-1, 250, 255, 1000}) frame.set(x, 0, true);
    for (int y : {-1, 122, 1000}) frame.set(0, y, true);
    CHECK(black_pixels(frame) == 0);
    for (size_t i = 0; i < Framebuffer::kSize; ++i) REQUIRE(frame.bytes()[i] == 0);
    CHECK_FALSE(frame.get(-1, 0));
    CHECK_FALSE(frame.get(250, 0));
    CHECK_FALSE(frame.get(0, 122));
}

TEST_CASE("the padding bits at the end of a row stay white") {
    Framebuffer frame;
    for (int x = 0; x < kScreenWidth; ++x) frame.set(x, 0, true);
    CHECK(frame.bytes()[31] == 0xC0);  // pixels 248 and 249, then 6 padding bits
}

TEST_CASE("blit at an offset") {
    // 11 × 3: a width that is not a whole number of bytes, at an x that is not aligned.
    const int w = 11;
    const int h = 3;
    std::vector<uint8_t> image = blank(w, h);
    put(image, w, 0, 0);
    put(image, w, 10, 0);
    put(image, w, 5, 1);
    put(image, w, 10, 2);
    Framebuffer frame;
    frame.blit(13, 40, image.data(), w, h);
    CHECK(frame.get(13, 40));
    CHECK(frame.get(23, 40));
    CHECK(frame.get(18, 41));
    CHECK(frame.get(23, 42));
    CHECK(black_pixels(frame) == 4);
}

TEST_CASE("blit writes white too") {
    Framebuffer frame;
    for (int y = 0; y < 10; ++y) {
        for (int x = 0; x < 10; ++x) frame.set(x, y, true);
    }
    const std::vector<uint8_t> image = blank(4, 4);
    frame.blit(2, 2, image.data(), 4, 4);
    CHECK(black_pixels(frame) == 100 - 16);
    CHECK_FALSE(frame.get(2, 2));
    CHECK_FALSE(frame.get(5, 5));
    CHECK(frame.get(6, 6));
}

TEST_CASE("blit is clipped at every edge") {
    const int w = 8;
    const int h = 8;
    std::vector<uint8_t> image = blank(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) put(image, w, x, y);
    }
    Framebuffer frame;
    frame.blit(-3, -2, image.data(), w, h);  // top left: 5 × 6 visible
    CHECK(black_pixels(frame) == 30);
    CHECK(frame.get(0, 0));
    CHECK(frame.get(4, 5));
    CHECK_FALSE(frame.get(5, 0));

    frame.clear();
    frame.blit(246, 119, image.data(), w, h);  // bottom right: 4 × 3 visible
    CHECK(black_pixels(frame) == 12);
    CHECK(frame.get(249, 121));
    CHECK(frame.bytes()[32 * 121 + 30] == 0x03);  // pixels 246 and 247
    CHECK(frame.bytes()[32 * 121 + 31] == 0xC0);  // 248 and 249, nothing in the padding

    frame.clear();
    frame.blit(250, 0, image.data(), w, h);
    frame.blit(0, 122, image.data(), w, h);
    frame.blit(-8, 0, image.data(), w, h);
    frame.blit(0, -8, image.data(), w, h);
    CHECK(black_pixels(frame) == 0);
}

TEST_CASE("the cover view places the cover on the left and the text on the right") {
    std::vector<uint8_t> cover = blank(kCoverSize, kCoverSize);
    for (uint8_t& b : cover) b = 0xFF;  // all black, padding included
    std::vector<uint8_t> text = blank(kTextWidth, kTextHeight);
    put(text, kTextWidth, 0, 0);
    put(text, kTextWidth, 127, 121);
    Framebuffer frame;
    draw_cover_view(frame, cover.data(), text.data());
    CHECK(frame.get(0, 0));
    CHECK(frame.get(121, 121));
    CHECK(frame.get(122, 0));    // the text's first pixel, not the cover's padding
    CHECK(frame.get(249, 121));  // the text's last pixel
    CHECK_FALSE(frame.get(123, 0));
    CHECK(black_pixels(frame) == kCoverSize * kCoverSize + 2);
}
