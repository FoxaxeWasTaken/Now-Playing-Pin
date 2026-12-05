#pragma once
// The states of the pin, its long presses and when it refreshes the screen (docs/firmware.md,
// "States", "Buttons", "Refresh policy"). Portable: the clock is passed to every call, in
// milliseconds, so delays and long presses are tested without waiting.
#include <cstdint>

#include "protocol.h"

namespace npp {

using protocol::PlaybackState;

// Starting values of docs/firmware.md, to tune.
constexpr uint32_t kPlaybackDelayMs = 5000;   // "a few seconds" of stable playback state
constexpr uint32_t kLinkLostDelayMs = 30000;  // before the disconnected badge
constexpr uint32_t kLinkBackDelayMs = 10000;  // after the hello, before removing it
constexpr uint32_t kSleepPressMs = 3000;      // KEY1
constexpr uint32_t kPairingPressMs = 5000;    // KEY2, no bond
constexpr uint32_t kErasePressMs = 10000;     // KEY2 and KEY3, with a bond
constexpr uint32_t kPairingWindowMs = 60000;
constexpr int kPairingAttempts = 3;
constexpr int kLowBatteryPercent = 20;

enum class State : uint8_t { unpaired, waiting, playing, paused, disconnected, sleep };
enum class Screen : uint8_t { unpaired, pairing, sleep_image, track };
enum class Badge : uint8_t { none, paused, disconnected };  // at most one state badge
enum class Key : uint8_t { key1, key2, key3 };

// What the screen shows. The badges only apply to the track screen.
struct Display {
    Screen screen = Screen::sleep_image;
    Badge badge = Badge::none;
    bool low_battery = false;
    bool has_passkey = false;  // pairing screen: the passkey of the attempt in progress
    uint32_t passkey = 0;
    bool operator==(const Display& other) const;
};

// Every call returns true when the screen must be refreshed now, with display().
class Pin {
   public:
    explicit Pin(bool bonded);
    // After a start or a wake from System OFF. With a bond, whatever is on the panel stays
    // (the sleep image after a wake); without one, the unpaired screen is drawn.
    bool start(uint32_t now);

    bool on_bundle(uint32_t now, PlaybackState playback);  // complete and checked
    bool on_playback(uint32_t now, PlaybackState playback);
    bool on_link_lost(uint32_t now);
    bool on_link_back(uint32_t now);  // the hello
    bool on_battery(uint32_t now, int percent);
    bool on_button(uint32_t now, Key key, bool pressed);
    bool on_pairing_attempt(uint32_t now, uint32_t passkey);
    bool on_pairing_failed(uint32_t now);
    bool on_paired(uint32_t now);
    bool tick(uint32_t now);

    State state() const { return state_; }
    bool pairing_window_open() const { return window_open_; }
    const Display& display() const { return shown_; }
    // KEY1 is released once the sleep image is on screen: a held key would wake the pin.
    bool ready_for_system_off() const { return state_ == State::sleep && !held_[0]; }

   private:
    Display wanted() const;
    bool refresh_now();
    bool refresh_after(uint32_t now, uint32_t delay);
    bool close_window();
    bool long_presses(uint32_t now);

    State state_;
    PlaybackState playback_ = PlaybackState::nothing_playing;
    bool low_battery_ = false;
    bool window_open_ = false;
    uint32_t window_opened_at_ = 0;
    int failures_ = 0;
    bool has_passkey_ = false;
    uint32_t passkey_ = 0;
    bool held_[3] = {};
    uint32_t pressed_at_[3] = {};
    uint32_t both_held_at_ = 0;  // KEY2 and KEY3
    bool fired_ = false;         // a long press fired: nothing more until every key is released
    bool due_ = false;
    uint32_t due_at_ = 0;
    Display shown_;
};

}  // namespace npp
