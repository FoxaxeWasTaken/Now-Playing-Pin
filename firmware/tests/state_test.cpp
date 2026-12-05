// The state machine, the long presses and the refresh triggers (docs/firmware.md, "States",
// "Buttons", "Refresh policy"; docs/testing.md, level 1 "Refresh triggers").
#include <doctest/doctest.h>

#include <cstdint>
#include <initializer_list>

#include "pin.h"

using namespace npp;

namespace {

constexpr auto kPlaying = PlaybackState::playing;
constexpr auto kPaused = PlaybackState::paused;
constexpr auto kNothing = PlaybackState::nothing_playing;

// Counts the refreshes asked between `from` and `to`, ticking every 100 ms.
int ticks(Pin& pin, uint32_t from, uint32_t to) {
    int refreshes = 0;
    for (uint32_t t = from; t != to; t += 100) refreshes += pin.tick(t) ? 1 : 0;
    return refreshes + (pin.tick(to) ? 1 : 0);
}

// A bonded pin showing a playing track, at time `now`.
Pin playing_pin(uint32_t now = 0) {
    Pin pin(true);
    pin.start(now);
    pin.on_link_back(now);
    pin.on_bundle(now, kPlaying);
    return pin;
}

// Holds `key` from `from` to `to`, ticking; returns the refreshes asked.
int hold(Pin& pin, Key key, uint32_t from, uint32_t to) {
    int refreshes = pin.on_button(from, key, true) ? 1 : 0;
    return refreshes + ticks(pin, from, to);
}

}  // namespace

TEST_CASE("start: a bonded pin waits and keeps the panel, an unbonded pin shows how to pair") {
    Pin bonded(true);
    CHECK_FALSE(bonded.start(0));
    CHECK(bonded.state() == State::waiting);

    Pin fresh(false);
    REQUIRE(fresh.start(0));
    CHECK(fresh.state() == State::unpaired);
    CHECK(fresh.display().screen == Screen::unpaired);
    CHECK_FALSE(fresh.pairing_window_open());
}

TEST_CASE("one refresh per bundle, with the badge of its playback state at once") {
    Pin pin(true);
    pin.start(0);
    REQUIRE(pin.on_bundle(100, kPlaying));
    CHECK(pin.state() == State::playing);
    CHECK(pin.display().screen == Screen::track);
    CHECK(pin.display().badge == Badge::none);

    REQUIRE(pin.on_bundle(200, kPaused));  // a new track, even with the same display
    CHECK(pin.state() == State::paused);
    CHECK(pin.display().badge == Badge::paused);

    REQUIRE(pin.on_bundle(300, kNothing));  // "nothing playing" is shown as paused
    CHECK(pin.state() == State::paused);
    CHECK(pin.display().badge == Badge::paused);

    REQUIRE(pin.on_bundle(400, kPlaying));
    CHECK(pin.state() == State::playing);
    CHECK(ticks(pin, 400, 60000) == 0);
}

TEST_CASE("a playback change shows its badge only once stable for the delay") {
    Pin pin = playing_pin();
    CHECK_FALSE(pin.on_playback(1000, kPaused));
    CHECK(pin.state() == State::paused);
    CHECK(ticks(pin, 1000, 1000 + kPlaybackDelayMs - 100) == 0);
    REQUIRE(pin.tick(1000 + kPlaybackDelayMs));
    CHECK(pin.display().badge == Badge::paused);

    CHECK_FALSE(pin.on_playback(10000, kPlaying));
    CHECK(pin.state() == State::playing);
    CHECK(ticks(pin, 10000, 10000 + kPlaybackDelayMs) == 1);
    CHECK(pin.display().badge == Badge::none);
}

TEST_CASE("a burst of play and pause costs one refresh, or none if it ends where it began") {
    Pin pin = playing_pin();
    // Each change restarts the delay: the badge appears 5 s after the last one.
    pin.on_playback(1000, kPaused);
    pin.on_playback(2000, kPlaying);
    pin.on_playback(3000, kPaused);
    pin.on_playback(4000, kNothing);
    CHECK(ticks(pin, 4000, 4000 + kPlaybackDelayMs - 100) == 0);
    CHECK(ticks(pin, 4000 + kPlaybackDelayMs - 100, 60000) == 1);
    CHECK(pin.display().badge == Badge::paused);

    pin.on_playback(70000, kPlaying);
    pin.on_playback(71000, kPaused);
    CHECK(ticks(pin, 71000, 130000) == 0);  // back to what is on screen
}

TEST_CASE("link lost: the disconnected badge after 30 s, none if the link comes back before") {
    Pin pin = playing_pin();
    CHECK_FALSE(pin.on_link_lost(1000));
    CHECK(pin.state() == State::disconnected);
    CHECK(ticks(pin, 1000, 1000 + kLinkLostDelayMs - 100) == 0);
    REQUIRE(pin.tick(1000 + kLinkLostDelayMs));
    CHECK(pin.display().badge == Badge::disconnected);

    Pin brief = playing_pin();
    brief.on_link_lost(1000);
    CHECK_FALSE(brief.on_link_back(20000));
    CHECK(brief.state() == State::playing);
    CHECK(ticks(brief, 20000, 120000) == 0);
}

TEST_CASE("the disconnected badge takes priority over paused") {
    Pin pin = playing_pin();
    pin.on_playback(0, kPaused);
    ticks(pin, 0, 10000);
    pin.on_link_lost(10000);
    CHECK(ticks(pin, 10000, 50000) == 1);
    CHECK(pin.display().badge == Badge::disconnected);
}

TEST_CASE("link back: the badge goes 10 s after the hello, or with the bundle if one comes") {
    Pin pin = playing_pin();
    pin.on_link_lost(0);
    ticks(pin, 0, 40000);
    REQUIRE(pin.display().badge == Badge::disconnected);
    CHECK_FALSE(pin.on_link_back(50000));
    CHECK(pin.state() == State::playing);
    CHECK(ticks(pin, 50000, 50000 + kLinkBackDelayMs - 100) == 0);
    REQUIRE(pin.tick(50000 + kLinkBackDelayMs));
    CHECK(pin.display().badge == Badge::none);

    Pin with_bundle = playing_pin();
    with_bundle.on_link_lost(0);
    ticks(with_bundle, 0, 40000);
    with_bundle.on_link_back(50000);
    REQUIRE(with_bundle.on_bundle(53000, kPlaying));
    CHECK(with_bundle.display().badge == Badge::none);
    CHECK(ticks(with_bundle, 53000, 120000) == 0);
}

TEST_CASE("link back to a paused track goes to Paused") {
    Pin pin = playing_pin();
    pin.on_playback(0, kPaused);
    pin.on_link_lost(1000);
    pin.on_link_back(2000);
    CHECK(pin.state() == State::paused);
}

TEST_CASE("low battery: no refresh by itself, the badge comes with the next refresh") {
    Pin pin = playing_pin();
    CHECK_FALSE(pin.on_battery(1000, 19));
    CHECK(ticks(pin, 1000, 100000) == 0);
    CHECK_FALSE(pin.display().low_battery);

    // A burst that ends where it began costs nothing, even with the battery now low.
    pin.on_playback(100000, kPaused);
    pin.on_playback(101000, kPlaying);
    CHECK(ticks(pin, 101000, 200000) == 0);

    REQUIRE(pin.on_bundle(200000, kPlaying));
    CHECK(pin.display().low_battery);
    CHECK(pin.display().badge == Badge::none);

    pin.on_battery(210000, 20);
    pin.on_playback(220000, kPaused);
    CHECK(ticks(pin, 220000, 300000) == 1);
    CHECK_FALSE(pin.display().low_battery);
    CHECK(pin.display().badge == Badge::paused);
}

TEST_CASE("KEY1 held 3 s: the sleep image, then System OFF once KEY1 is released") {
    for (State from : {State::playing, State::paused, State::disconnected}) {
        CAPTURE(static_cast<int>(from));
        Pin pin = playing_pin();
        if (from == State::paused) pin.on_playback(0, kPaused);
        if (from == State::disconnected) pin.on_link_lost(0);
        REQUIRE(pin.state() == from);
        CHECK(hold(pin, Key::key1, 1000, 1000 + kSleepPressMs - 100) == 0);
        REQUIRE(pin.tick(1000 + kSleepPressMs));
        CHECK(pin.state() == State::sleep);
        CHECK(pin.display().screen == Screen::sleep_image);
        CHECK_FALSE(pin.ready_for_system_off());
        CHECK_FALSE(pin.on_button(9000, Key::key1, false));
        CHECK(pin.ready_for_system_off());
    }
}

TEST_CASE("a short KEY1 press does not sleep, nor do pending delays survive the sleep") {
    Pin pin = playing_pin();
    pin.on_button(1000, Key::key1, true);
    CHECK_FALSE(pin.on_button(1500, Key::key1, false));
    CHECK(ticks(pin, 1500, 10000) == 0);
    CHECK(pin.state() == State::playing);

    pin.on_playback(10000, kPaused);
    hold(pin, Key::key1, 10000, 10000 + kSleepPressMs);
    REQUIRE(pin.state() == State::sleep);
    pin.on_button(14000, Key::key1, false);
    CHECK(ticks(pin, 14000, 100000) == 0);
    CHECK_FALSE(pin.on_bundle(100000, kPlaying));
    CHECK_FALSE(pin.on_link_lost(100000));
    CHECK(pin.state() == State::sleep);
}

TEST_CASE("KEY1 held does not sleep a pin that waits or is unpaired") {
    Pin waiting(true);
    waiting.start(0);
    CHECK(hold(waiting, Key::key1, 0, 10000) == 0);
    CHECK(waiting.state() == State::waiting);

    Pin unpaired(false);
    unpaired.start(0);
    CHECK(hold(unpaired, Key::key1, 0, 10000) == 0);
    CHECK(unpaired.state() == State::unpaired);
}

TEST_CASE("KEY2 held 5 s without a bond opens the pairing window") {
    Pin pin(false);
    pin.start(0);
    CHECK(hold(pin, Key::key2, 1000, 1000 + kPairingPressMs - 100) == 0);
    REQUIRE(pin.tick(1000 + kPairingPressMs));
    CHECK(pin.pairing_window_open());
    CHECK(pin.display().screen == Screen::pairing);
    CHECK_FALSE(pin.display().has_passkey);  // the passkey comes with the phone's request
    CHECK(ticks(pin, 1000 + kPairingPressMs, 1000 + kPairingPressMs + 10000) == 0);

    Pin bonded = playing_pin();
    CHECK(hold(bonded, Key::key2, 1000, 20000) == 0);
    CHECK_FALSE(bonded.pairing_window_open());
}

TEST_CASE("each pairing attempt shows its passkey; success closes the window") {
    Pin pin(false);
    pin.start(0);
    hold(pin, Key::key2, 0, kPairingPressMs);
    pin.on_button(6000, Key::key2, false);

    REQUIRE(pin.on_pairing_attempt(7000, 12345));
    CHECK(pin.display().screen == Screen::pairing);
    CHECK(pin.display().has_passkey);
    CHECK(pin.display().passkey == 12345);  // shown as 012345

    REQUIRE(pin.on_paired(9000));
    CHECK_FALSE(pin.pairing_window_open());
    CHECK(pin.state() == State::waiting);
    CHECK(pin.display().screen == Screen::sleep_image);
    REQUIRE(pin.on_bundle(10000, kPlaying));
    CHECK(pin.state() == State::playing);
}

TEST_CASE("the pairing window closes after 3 failed attempts or after 60 s") {
    Pin pin(false);
    pin.start(0);
    hold(pin, Key::key2, 0, kPairingPressMs);
    pin.on_button(6000, Key::key2, false);
    for (int i = 0; i < kPairingAttempts; ++i) {
        REQUIRE(pin.on_pairing_attempt(7000 + i * 1000, 678901));
        const bool last = i == kPairingAttempts - 1;
        CHECK(pin.on_pairing_failed(7500 + i * 1000) == last);
    }
    CHECK_FALSE(pin.pairing_window_open());
    CHECK(pin.state() == State::unpaired);
    CHECK(pin.display().screen == Screen::unpaired);
    CHECK_FALSE(pin.on_pairing_attempt(11000, 111111));  // window closed
    CHECK_FALSE(pin.on_paired(11000));
    CHECK(pin.state() == State::unpaired);

    Pin slow(false);
    slow.start(0);
    hold(slow, Key::key2, 0, kPairingPressMs);
    slow.on_button(6000, Key::key2, false);
    CHECK(ticks(slow, 6000, kPairingPressMs + kPairingWindowMs - 100) == 0);
    REQUIRE(slow.tick(kPairingPressMs + kPairingWindowMs));
    CHECK_FALSE(slow.pairing_window_open());
    CHECK(slow.display().screen == Screen::unpaired);
}

TEST_CASE("KEY2 and KEY3 held 10 s with a bond erase it, without opening the window after") {
    Pin pin = playing_pin();
    pin.on_button(1000, Key::key2, true);
    pin.on_button(1200, Key::key3, true);  // the 10 s count from when both are held
    CHECK(ticks(pin, 1200, 1200 + kErasePressMs - 100) == 0);
    REQUIRE(pin.tick(1200 + kErasePressMs));
    CHECK(pin.state() == State::unpaired);
    CHECK(pin.display().screen == Screen::unpaired);

    // Still held: KEY2 does not go on to open the pairing window.
    CHECK(ticks(pin, 1200 + kErasePressMs, 30000) == 0);
    CHECK_FALSE(pin.pairing_window_open());
    pin.on_button(30000, Key::key2, false);
    pin.on_button(30000, Key::key3, false);
    CHECK(hold(pin, Key::key2, 31000, 31000 + kPairingPressMs) == 1);
    CHECK(pin.pairing_window_open());
}

TEST_CASE("the erase gesture does nothing without a bond, and releasing a key restarts it") {
    Pin unpaired(false);
    unpaired.start(0);
    unpaired.on_button(0, Key::key3, true);
    unpaired.on_button(0, Key::key2, true);
    ticks(unpaired, 0, 20000);
    CHECK(unpaired.state() == State::unpaired);

    Pin pin = playing_pin();
    pin.on_button(0, Key::key2, true);
    pin.on_button(0, Key::key3, true);
    ticks(pin, 0, 9000);
    pin.on_button(9000, Key::key3, false);
    pin.on_button(9500, Key::key3, true);
    CHECK(ticks(pin, 9500, 9500 + kErasePressMs - 100) == 0);
    CHECK(pin.tick(9500 + kErasePressMs));
    CHECK(pin.state() == State::unpaired);
}

TEST_CASE("delays and long presses hold across the wrap of the millisecond clock") {
    const uint32_t near_end = UINT32_MAX - 1000;
    Pin pin = playing_pin(near_end);
    pin.on_playback(near_end, kPaused);
    CHECK_FALSE(pin.tick(near_end + 2000));  // wrapped, 2 s later
    CHECK(pin.tick(near_end + kPlaybackDelayMs));
    CHECK(pin.display().badge == Badge::paused);

    pin.on_button(near_end + 6000, Key::key1, true);
    CHECK_FALSE(pin.tick(near_end + 6000 + kSleepPressMs - 100));
    CHECK(pin.tick(near_end + 6000 + kSleepPressMs));
    CHECK(pin.state() == State::sleep);
}
