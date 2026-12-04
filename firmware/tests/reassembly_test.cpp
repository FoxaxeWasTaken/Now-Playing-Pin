// Reassembly of a bundle from packets (docs/testing.md, level 1 "Reassembly"), then a short
// fuzzing run under the sanitizers.
#include "reassembly.h"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>

using namespace npp::protocol;

namespace {

using Bytes = std::vector<uint8_t>;

constexpr size_t kChunk = 240;  // image bytes per packet at an MTU of 247
constexpr char kLink[] = "https://open.spotify.com/track/4uLU6hMCjMI75M1A2tKUQC";

// A bundle as the phone would send it, with images that differ byte by byte.
struct Sent {
    uint16_t counter;
    Bytes cover = Bytes(kCoverBytes);
    Bytes text = Bytes(kTextBytes);
    std::vector<Bytes> cover_packets;
    std::vector<Bytes> text_packets;

    explicit Sent(uint16_t c) : counter(c) {
        for (size_t i = 0; i < cover.size(); ++i) cover[i] = static_cast<uint8_t>(i * 7 + c);
        for (size_t i = 0; i < text.size(); ++i) text[i] = static_cast<uint8_t>(i * 13 + c);
        cover_packets = packets(cover);
        text_packets = packets(text);
    }

    Bytes packet(const Bytes& image, size_t offset, size_t size) const {
        Bytes out(kPacketHeader + size);
        ImagePacket p;
        p.counter = counter;
        p.offset = static_cast<uint16_t>(offset);
        p.data = image.data() + offset;
        p.size = size;
        out.resize(encode_image_packet(p, out.data()));
        return out;
    }

    std::vector<Bytes> packets(const Bytes& image) const {
        std::vector<Bytes> out;
        for (size_t at = 0; at < image.size(); at += kChunk) {
            out.push_back(packet(image, at, std::min(kChunk, image.size() - at)));
        }
        return out;
    }

    uint32_t identity() const {
        uint32_t crc = crc32(0, cover.data(), cover.size());
        crc = crc32(crc, text.data(), text.size());
        return crc32(crc, reinterpret_cast<const uint8_t*>(kLink), std::strlen(kLink));
    }

    Bytes open() const {
        Track t;
        t.type = Track::Type::open;
        t.counter = counter;
        t.state = PlaybackState::playing;
        t.cover_width = kCoverWidth;
        t.cover_height = kCoverHeight;
        t.text_width = kTextWidth;
        t.text_height = kTextHeight;
        t.link_length = static_cast<uint8_t>(std::strlen(kLink));
        std::memcpy(t.link, kLink, t.link_length);
        Bytes out(kMaxMessage);
        out.resize(encode_track(t, out.data()));
        return out;
    }

    Bytes end(uint32_t identity) const {
        Track t;
        t.type = Track::Type::end;
        t.counter = counter;
        t.identity = identity;
        Bytes out(kMaxMessage);
        out.resize(encode_track(t, out.data()));
        return out;
    }
    Bytes end() const { return end(identity()); }
};

Outcome track(Reassembler& r, const Bytes& b) { return r.on_track(b.data(), b.size()); }
Outcome cover(Reassembler& r, const Bytes& b) { return r.on_cover(b.data(), b.size()); }
Outcome text(Reassembler& r, const Bytes& b) { return r.on_text(b.data(), b.size()); }

void send_images(Reassembler& r, const Sent& s) {
    for (const Bytes& p : s.cover_packets) CHECK_FALSE(cover(r, p).notify);
    for (const Bytes& p : s.text_packets) CHECK_FALSE(text(r, p).notify);
}

void check_acknowledged(const Outcome& o, const Reassembler& r, const Sent& s) {
    CHECK(o.complete);
    CHECK(o.notify);
    CHECK(o.reply.type == Control::Type::acknowledgement);
    CHECK(o.reply.counter == s.counter);
    REQUIRE(r.holds_bundle());
    const Bundle& b = r.bundle();
    CHECK(b.counter == s.counter);
    CHECK(b.state == PlaybackState::playing);
    CHECK(std::equal(s.cover.begin(), s.cover.end(), b.cover));
    CHECK(std::equal(s.text.begin(), s.text.end(), b.text));
    CHECK(b.link_length == std::strlen(kLink));
    CHECK(std::memcmp(b.link, kLink, b.link_length) == 0);
    CHECK(b.identity == s.identity());
}

void check_resend(const Outcome& o, uint16_t counter) {
    CHECK_FALSE(o.complete);
    CHECK(o.notify);
    CHECK(o.reply.type == Control::Type::resend_request);
    CHECK(o.reply.counter == counter);
}

void check_refused(const Outcome& o, Error reason) {
    CHECK_FALSE(o.complete);
    CHECK(o.notify);
    CHECK(o.reply.type == Control::Type::refusal);
    CHECK(o.reply.reason == reason);
}

}  // namespace

TEST_CASE("a bundle sent in order is acknowledged and held") {
    Reassembler r;
    const Sent s(7);
    CHECK_FALSE(r.holds_bundle());
    CHECK_FALSE(track(r, s.open()).notify);
    send_images(r, s);
    check_acknowledged(track(r, s.end()), r, s);
}

TEST_CASE("the identity is the CRC-32 of the cover, the text and the link") {
    Reassembler r;
    const Sent s(1);
    track(r, s.open());
    send_images(r, s);
    track(r, s.end());
    const Bundle& b = r.bundle();
    uint32_t crc = crc32(0, b.cover, kCoverBytes);
    crc = crc32(crc, b.text, kTextBytes);
    crc = crc32(crc, reinterpret_cast<const uint8_t*>(b.link), b.link_length);
    CHECK(b.identity == crc);
}

TEST_CASE("packets out of order") {
    Reassembler r;
    Sent s(8);
    std::reverse(s.cover_packets.begin(), s.cover_packets.end());
    std::reverse(s.text_packets.begin(), s.text_packets.end());
    track(r, s.open());
    for (const Bytes& p : s.text_packets) text(r, p);  // text before cover
    for (const Bytes& p : s.cover_packets) cover(r, p);
    check_acknowledged(track(r, s.end()), r, s);
}

TEST_CASE("a duplicate packet changes nothing") {
    Reassembler r;
    const Sent s(9);
    track(r, s.open());
    send_images(r, s);
    cover(r, s.cover_packets[3]);
    text(r, s.text_packets[0]);
    check_acknowledged(track(r, s.end()), r, s);
}

TEST_CASE("a missing chunk leads to a resend request, and the previous bundle stays") {
    Reassembler r;
    const Sent first(1);
    track(r, first.open());
    send_images(r, first);
    track(r, first.end());

    const Sent s(2);
    track(r, s.open());
    for (size_t i = 0; i < s.cover_packets.size(); ++i) {
        if (i != 4) cover(r, s.cover_packets[i]);
    }
    for (const Bytes& p : s.text_packets) text(r, p);
    check_resend(track(r, s.end()), s.counter);
    CHECK(r.bundle().counter == first.counter);
}

TEST_CASE("a packet whose counter differs from the bundle in progress is dropped") {
    Reassembler r;
    const Sent s(10);
    const Sent other(11);
    track(r, s.open());
    send_images(r, s);
    const Outcome o = cover(r, other.cover_packets[0]);  // other bytes at the same offset
    CHECK_FALSE(o.notify);
    CHECK_FALSE(o.complete);
    check_acknowledged(track(r, s.end()), r, s);
}

TEST_CASE("a packet that does not fill in a gap does not complete a bundle") {
    Reassembler r;
    const Sent s(12);
    const Sent other(13);
    track(r, s.open());
    for (size_t i = 1; i < s.cover_packets.size(); ++i) cover(r, s.cover_packets[i]);
    for (const Bytes& p : s.text_packets) text(r, p);
    cover(r, other.cover_packets[0]);  // the missing offset, with another counter
    check_resend(track(r, s.end()), s.counter);
}

TEST_CASE("image packets with no bundle in progress are dropped") {
    Reassembler r;
    const Sent s(14);
    CHECK_FALSE(cover(r, s.cover_packets[0]).notify);
    check_resend(track(r, s.end()), s.counter);
    CHECK_FALSE(r.holds_bundle());
}

TEST_CASE("a packet beyond the end of its image is dropped") {
    Reassembler r;
    const Sent s(15);
    track(r, s.open());
    const Bytes beyond = s.packet(s.cover, kCoverBytes - 10, 10);
    Bytes past = beyond;
    past[2] = static_cast<uint8_t>((kCoverBytes - 5) & 0xFF);  // offset moved 5 bytes on
    past[3] = static_cast<uint8_t>((kCoverBytes - 5) >> 8);
    const Outcome o = cover(r, past);
    CHECK_FALSE(o.notify);
    send_images(r, s);
    check_acknowledged(track(r, s.end()), r, s);
}

TEST_CASE("a packet with no data is refused as malformed") {
    Reassembler r;
    const Sent s(16);
    track(r, s.open());
    const Bytes empty(s.cover_packets[0].begin(), s.cover_packets[0].begin() + kPacketHeader);
    check_refused(cover(r, empty), Error::malformed);
    send_images(r, s);
    check_acknowledged(track(r, s.end()), r, s);
}

TEST_CASE("a new bundle in the middle of a transfer cancels the one in progress") {
    Reassembler r;
    const Sent a(20);
    const Sent b(21);
    track(r, a.open());
    for (size_t i = 0; i < 3; ++i) cover(r, a.cover_packets[i]);
    track(r, b.open());
    for (size_t i = 3; i < a.cover_packets.size(); ++i) cover(r, a.cover_packets[i]);  // dropped
    send_images(r, b);
    check_resend(track(r, a.end()), a.counter);  // a is no longer in progress
    track(r, b.open());                          // a new attempt for b
    send_images(r, b);
    check_acknowledged(track(r, b.end()), r, b);
}

TEST_CASE("an End whose counter is not the bundle in progress asks for a resend") {
    Reassembler r;
    const Sent a(30);
    const Sent b(31);
    track(r, a.open());
    send_images(r, a);
    check_resend(track(r, b.end()), b.counter);
    check_acknowledged(track(r, a.end()), r, a);  // a is still in progress
}

TEST_CASE("a CRC mismatch leads to a resend request and drops the bundle in progress") {
    Reassembler r;
    const Sent s(40);
    track(r, s.open());
    send_images(r, s);
    check_resend(track(r, s.end(s.identity() ^ 1)), s.counter);
    CHECK_FALSE(r.holds_bundle());
    check_resend(track(r, s.end()), s.counter);  // nothing in progress any more
}

TEST_CASE("an unknown protocol version is refused and changes nothing") {
    Reassembler r;
    const Sent s(50);
    track(r, s.open());
    send_images(r, s);
    Bytes open = Sent(51).open();
    open[0] = 1;
    check_refused(track(r, open), Error::unknown_version);
    check_acknowledged(track(r, s.end()), r, s);  // 50 is still in progress
}

TEST_CASE("an image size the pin cannot place is refused and changes nothing") {
    Reassembler r;
    const Sent s(60);
    track(r, s.open());
    send_images(r, s);
    Bytes open = Sent(61).open();
    open[5] = 120;  // cover width
    check_refused(track(r, open), Error::image_size);
    check_acknowledged(track(r, s.end()), r, s);
}

TEST_CASE("a malformed Track message is refused") {
    Reassembler r;
    check_refused(track(r, Bytes{0}), Error::malformed);
    check_refused(r.on_track(nullptr, 0), Error::malformed);
}

TEST_CASE("the reassembler survives random messages under the sanitizers") {
    std::mt19937 random(20261204);  // fixed seed, so that a failure can be replayed
    auto below = [&](size_t n) { return std::uniform_int_distribution<size_t>(0, n - 1)(random); };
    const Sent sent[] = {Sent(100), Sent(101)};
    Reassembler r;
    for (int round = 0; round < 50000; ++round) {
        const Sent& s = sent[below(2)];
        Bytes bytes;
        const size_t kind = below(3);
        switch (below(4)) {
            case 0:
                bytes = kind == 0 ? s.open() : s.end();
                break;
            case 1:
                bytes = kind == 0 ? s.cover_packets[below(s.cover_packets.size())]
                                  : s.text_packets[below(s.text_packets.size())];
                break;
            case 2:  // random bytes
                bytes.resize(below(kMaxMessage + kChunk));
                for (uint8_t& b : bytes) b = static_cast<uint8_t>(below(256));
                break;
            default:  // a valid message with a few bytes changed or cut
                bytes = kind == 0 ? s.open() : s.cover_packets[below(s.cover_packets.size())];
                for (int i = 0; i < 3; ++i)
                    bytes[below(bytes.size())] = static_cast<uint8_t>(below(256));
                bytes.resize(below(bytes.size() + 1));
                break;
        }
        Outcome o;
        switch (below(3)) {
            case 0:
                o = r.on_track(bytes.data(), bytes.size());
                break;
            case 1:
                o = r.on_cover(bytes.data(), bytes.size());
                break;
            default:
                o = r.on_text(bytes.data(), bytes.size());
                break;
        }
        if (o.complete) {
            REQUIRE(r.holds_bundle());
            const Bundle& b = r.bundle();
            uint32_t crc = crc32(0, b.cover, kCoverBytes);
            crc = crc32(crc, b.text, kTextBytes);
            crc = crc32(crc, reinterpret_cast<const uint8_t*>(b.link), b.link_length);
            REQUIRE(b.identity == crc);
        }
    }
}
