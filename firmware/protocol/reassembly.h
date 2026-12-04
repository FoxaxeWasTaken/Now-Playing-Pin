#pragma once
// Reassembly of one bundle from the messages the phone writes on Track, Cover and Text
// (docs/protocol.md, "Transfer of one bundle"). Portable: no Arduino, no allocation.
#include <cstddef>
#include <cstdint>

#include "protocol.h"

namespace npp::protocol {

constexpr size_t kCoverBytes = (kCoverWidth + 7) / 8 * kCoverHeight;  // 1,952
constexpr size_t kTextBytes = (kTextWidth + 7) / 8 * kTextHeight;     // 1,952

struct Bundle {
    uint16_t counter = 0;
    PlaybackState state = PlaybackState::nothing_playing;
    uint8_t cover[kCoverBytes] = {};
    uint8_t text[kTextBytes] = {};
    uint8_t link_length = 0;
    char link[kMaxLink] = {};
    uint32_t identity = 0;  // CRC-32 of cover, text and link (docs/protocol.md, "Track: End")
};

// What the pin does after one message: notify `reply` on Control when `notify` is set, and
// refresh the screen with Reassembler::bundle() when `complete` is set.
struct Outcome {
    bool notify = false;
    Control reply;
    bool complete = false;
};

class Reassembler {
   public:
    Outcome on_track(const uint8_t* bytes, size_t size);
    Outcome on_cover(const uint8_t* bytes, size_t size);
    Outcome on_text(const uint8_t* bytes, size_t size);

    // The last complete and checked bundle. It stays while the next one is received.
    bool holds_bundle() const { return holds_; }
    const Bundle& bundle() const { return held_; }

   private:
    Outcome on_image(const uint8_t* bytes, size_t size, uint8_t* image, uint8_t* received,
                     size_t image_size);
    bool all_received() const;

    Bundle progress_;
    bool in_progress_ = false;
    uint8_t cover_received_[(kCoverBytes + 7) / 8] = {};  // one bit per byte of the image
    uint8_t text_received_[(kTextBytes + 7) / 8] = {};
    Bundle held_;
    bool holds_ = false;
};

}  // namespace npp::protocol
