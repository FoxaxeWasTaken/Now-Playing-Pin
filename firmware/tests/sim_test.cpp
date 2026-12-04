// The simulator's PBM files, then the golden image of the cover view (docs/testing.md,
// level 3). To regenerate the golden image, deliberately, see CLAUDE.md, "Commands".
#include <doctest/doctest.h>

#include <cstdint>
#include <string>
#include <vector>

#include "framebuffer.h"
#include "pbm.h"
#include "view.h"

using namespace npp;
using namespace npp::sim;

namespace {

std::vector<uint8_t> bytes_of(const std::string& text) { return {text.begin(), text.end()}; }

Image load(const std::string& path) {
    std::vector<uint8_t> bytes;
    REQUIRE(read_file(path, bytes));
    Image image;
    REQUIRE(decode_pbm(bytes, image));
    return image;
}

}  // namespace

TEST_CASE("a PBM file is a P4 header and the pixels as they are") {
    Image image;
    image.width = 10;
    image.height = 2;
    image.bits = {0x80, 0x40, 0xFF, 0xC0};
    const std::vector<uint8_t> expected = {'P', '4',  '\n', '1',  '0',  ' ',
                                           '2', '\n', 0x80, 0x40, 0xFF, 0xC0};
    CHECK(encode_pbm(image) == expected);

    Image back;
    REQUIRE(decode_pbm(expected, back));
    CHECK(back.width == 10);
    CHECK(back.height == 2);
    CHECK(back.bits == image.bits);
}

TEST_CASE("a PBM header may hold comments and any whitespace") {
    std::vector<uint8_t> bytes = bytes_of("P4\n# drawn for the tests\n3\t\n 1\n");
    bytes.push_back(0xA0);
    Image image;
    REQUIRE(decode_pbm(bytes, image));
    CHECK(image.width == 3);
    CHECK(image.height == 1);
    CHECK(image.bits == std::vector<uint8_t>{0xA0});
}

TEST_CASE("what is not a complete P4 image is refused") {
    Image image;
    CHECK_FALSE(decode_pbm({}, image));
    CHECK_FALSE(decode_pbm(bytes_of("P1\n1 1\n1"), image));  // plain PBM
    CHECK_FALSE(decode_pbm(bytes_of("P4\n8 2\n"), image));   // no pixels
    std::vector<uint8_t> short_pixels = bytes_of("P4\n8 2\n");
    short_pixels.push_back(0);
    CHECK_FALSE(decode_pbm(short_pixels, image));
    std::vector<uint8_t> long_pixels = bytes_of("P4\n8 1\n");
    long_pixels.insert(long_pixels.end(), {0, 0});
    CHECK_FALSE(decode_pbm(long_pixels, image));
    CHECK_FALSE(decode_pbm(bytes_of("P4\n0 1\n"), image));
    CHECK_FALSE(decode_pbm(bytes_of("P4\n-1 1\n"), image));
    CHECK_FALSE(decode_pbm(bytes_of("P4\n99999999999 1\n"), image));
    CHECK_FALSE(decode_pbm(bytes_of("P4\n# no end"), image));
}

TEST_CASE("golden image: the cover view") {
    const std::string dir = NPP_TEST_DATA_DIR;
    const Image cover = load(dir + "/cover.pbm");
    const Image text = load(dir + "/text.pbm");
    REQUIRE(cover.width == kCoverSize);
    REQUIRE(cover.height == kCoverSize);
    REQUIRE(text.width == kTextWidth);
    REQUIRE(text.height == kTextHeight);

    Framebuffer frame;
    draw_cover_view(frame, cover.bits.data(), text.bits.data());
    Image rendered;
    rendered.width = kScreenWidth;
    rendered.height = kScreenHeight;
    rendered.bits.assign(frame.bytes(), frame.bytes() + Framebuffer::kSize);

    std::vector<uint8_t> golden;
    REQUIRE(read_file(dir + "/golden/cover_view.pbm", golden));
    CHECK(encode_pbm(rendered) == golden);  // byte for byte
}
