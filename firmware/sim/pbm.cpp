#include "pbm.h"

#include <cctype>
#include <fstream>
#include <iterator>

namespace npp::sim {

namespace {

constexpr long kMaxSide = 10000;

// Reads a positive decimal number after whitespace and comments; false if there is none.
bool read_number(const std::vector<uint8_t>& bytes, size_t& at, long& out) {
    while (at < bytes.size()) {
        if (bytes[at] == '#') {
            while (at < bytes.size() && bytes[at] != '\n') ++at;
        } else if (std::isspace(bytes[at])) {
            ++at;
        } else {
            break;
        }
    }
    out = 0;
    const size_t start = at;
    while (at < bytes.size() && std::isdigit(bytes[at])) {
        out = out * 10 + (bytes[at] - '0');
        if (out > kMaxSide) return false;
        ++at;
    }
    return at > start && out > 0;
}

}  // namespace

std::vector<uint8_t> encode_pbm(const Image& image) {
    const std::string header =
        "P4\n" + std::to_string(image.width) + " " + std::to_string(image.height) + "\n";
    std::vector<uint8_t> out(header.begin(), header.end());
    out.insert(out.end(), image.bits.begin(), image.bits.end());
    return out;
}

bool decode_pbm(const std::vector<uint8_t>& bytes, Image& out) {
    if (bytes.size() < 2 || bytes[0] != 'P' || bytes[1] != '4') return false;
    size_t at = 2;
    long width = 0;
    long height = 0;
    if (!read_number(bytes, at, width) || !read_number(bytes, at, height)) return false;
    if (at >= bytes.size() || !std::isspace(bytes[at])) return false;
    ++at;  // the single whitespace before the pixels
    const size_t size = static_cast<size_t>((width + 7) / 8 * height);
    if (bytes.size() - at != size) return false;
    out.width = static_cast<int>(width);
    out.height = static_cast<int>(height);
    out.bits.assign(bytes.begin() + static_cast<long>(at), bytes.end());
    return true;
}

bool read_file(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return !in.bad();
}

bool write_file(const std::string& path, const std::vector<uint8_t>& bytes) {
    std::ofstream file(path, std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()),
               static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(file);
}

}  // namespace npp::sim
