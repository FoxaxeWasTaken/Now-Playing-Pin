#pragma once
// Binary PBM (P4) files, the image format of the simulator and of the golden images. P4 has
// the image layout of the protocol, so the pixels are copied as they are. PC only.
#include <cstdint>
#include <string>
#include <vector>

namespace npp::sim {

struct Image {
    int width = 0;
    int height = 0;
    std::vector<uint8_t> bits;  // rows padded to a byte, 1 is black
};

std::vector<uint8_t> encode_pbm(const Image& image);
// Returns false if the bytes are not a complete P4 image.
bool decode_pbm(const std::vector<uint8_t>& bytes, Image& out);

// Whole-file helpers; false on any I/O error.
bool read_file(const std::string& path, std::vector<uint8_t>& out);
bool write_file(const std::string& path, const std::vector<uint8_t>& bytes);

}  // namespace npp::sim
