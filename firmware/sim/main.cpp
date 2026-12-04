// The simulator: renders the cover view from a cover and a text bitmap, and writes it as a
// PBM image. Usage: sim <cover.pbm> <text.pbm> <out.pbm>
#include <cstdio>

#include "framebuffer.h"
#include "pbm.h"
#include "view.h"

namespace {

bool load(const char* path, int width, int height, npp::sim::Image& out) {
    std::vector<uint8_t> bytes;
    if (!npp::sim::read_file(path, bytes) || !npp::sim::decode_pbm(bytes, out)) {
        std::fprintf(stderr, "%s: not a readable PBM (P4) file\n", path);
        return false;
    }
    if (out.width != width || out.height != height) {
        std::fprintf(stderr, "%s: %d x %d, expected %d x %d\n", path, out.width, out.height, width,
                     height);
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 4) {
        std::fprintf(stderr, "usage: sim <cover.pbm> <text.pbm> <out.pbm>\n");
        return 2;
    }
    npp::sim::Image cover;
    npp::sim::Image text;
    if (!load(argv[1], npp::kCoverSize, npp::kCoverSize, cover) ||
        !load(argv[2], npp::kTextWidth, npp::kTextHeight, text)) {
        return 1;
    }
    npp::Framebuffer frame;
    npp::draw_cover_view(frame, cover.bits.data(), text.bits.data());
    npp::sim::Image out;
    out.width = npp::kScreenWidth;
    out.height = npp::kScreenHeight;
    out.bits.assign(frame.bytes(), frame.bytes() + npp::Framebuffer::kSize);
    if (!npp::sim::write_file(argv[3], npp::sim::encode_pbm(out))) {
        std::fprintf(stderr, "%s: cannot write\n", argv[3]);
        return 1;
    }
    return 0;
}
