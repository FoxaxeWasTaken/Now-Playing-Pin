#include "reassembly.h"

namespace npp::protocol {

namespace {

Outcome reply(Control::Type type, uint16_t counter) {
    Outcome o;
    o.notify = true;
    o.reply.type = type;
    o.reply.counter = counter;
    return o;
}

Outcome refusal(Error reason) {
    Outcome o;
    o.notify = true;
    o.reply.type = Control::Type::refusal;
    o.reply.reason = reason;
    return o;
}

bool all_set(const uint8_t* bits, size_t count) {
    for (size_t i = 0; i < count; ++i) {
        if (!(bits[i / 8] & (1u << (i % 8)))) return false;
    }
    return true;
}

}  // namespace

// A refused message changes nothing: the bundle in progress and the bundle held stay.
Outcome Reassembler::on_track(const uint8_t* bytes, size_t size) {
    Track track;
    const Error error = decode_track(bytes, size, track);
    if (error != Error::none) return refusal(error);

    if (track.type == Track::Type::open) {
        progress_ = Bundle{};
        progress_.counter = track.counter;
        progress_.state = track.state;
        progress_.link_length = track.link_length;
        for (size_t i = 0; i < track.link_length; ++i) progress_.link[i] = track.link[i];
        for (uint8_t& b : cover_received_) b = 0;
        for (uint8_t& b : text_received_) b = 0;
        in_progress_ = true;
        return {};
    }

    // End: an End for another bundle leaves the one in progress alone.
    if (!in_progress_ || track.counter != progress_.counter) {
        return reply(Control::Type::resend_request, track.counter);
    }
    in_progress_ = false;
    uint32_t crc = crc32(0, progress_.cover, kCoverBytes);
    crc = crc32(crc, progress_.text, kTextBytes);
    crc = crc32(crc, reinterpret_cast<const uint8_t*>(progress_.link), progress_.link_length);
    if (!all_received() || crc != track.identity) {
        return reply(Control::Type::resend_request, track.counter);
    }
    progress_.identity = crc;
    held_ = progress_;
    holds_ = true;
    Outcome o = reply(Control::Type::acknowledgement, track.counter);
    o.complete = true;
    return o;
}

Outcome Reassembler::on_cover(const uint8_t* bytes, size_t size) {
    return on_image(bytes, size, progress_.cover, cover_received_, kCoverBytes);
}

Outcome Reassembler::on_text(const uint8_t* bytes, size_t size) {
    return on_image(bytes, size, progress_.text, text_received_, kTextBytes);
}

// A packet beyond its image, or for another bundle than the one in progress, is dropped.
Outcome Reassembler::on_image(const uint8_t* bytes, size_t size, uint8_t* image, uint8_t* received,
                              size_t image_size) {
    ImagePacket packet;
    const Error error = decode_image_packet(bytes, size, image_size, packet);
    if (error == Error::beyond_image) return {};
    if (error != Error::none) return refusal(error);
    if (!in_progress_ || packet.counter != progress_.counter) return {};
    for (size_t i = 0; i < packet.size; ++i) {
        const size_t at = packet.offset + i;
        image[at] = packet.data[i];
        received[at / 8] = static_cast<uint8_t>(received[at / 8] | 1u << (at % 8));
    }
    return {};
}

bool Reassembler::all_received() const {
    return all_set(cover_received_, kCoverBytes) && all_set(text_received_, kTextBytes);
}

}  // namespace npp::protocol
