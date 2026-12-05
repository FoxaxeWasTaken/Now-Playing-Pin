#include "pin.h"

namespace npp {

namespace {

// Unsigned subtraction: right across the wrap of the clock, every 49 days.
bool elapsed(uint32_t now, uint32_t since, uint32_t duration) { return now - since >= duration; }

bool on_track(State state) {
    return state == State::playing || state == State::paused || state == State::disconnected;
}

State from_playback(PlaybackState playback) {
    return playback == PlaybackState::playing ? State::playing : State::paused;
}

}  // namespace

bool Display::operator==(const Display& other) const {
    return screen == other.screen && badge == other.badge && low_battery == other.low_battery &&
           has_passkey == other.has_passkey && passkey == other.passkey;
}

Pin::Pin(bool bonded) : state_(bonded ? State::waiting : State::unpaired) {}

bool Pin::start(uint32_t) { return state_ == State::unpaired && refresh_now(); }

Display Pin::wanted() const {
    Display display;
    switch (state_) {
        case State::unpaired:
            display.screen = window_open_ ? Screen::pairing : Screen::unpaired;
            display.has_passkey = window_open_ && has_passkey_;
            display.passkey = display.has_passkey ? passkey_ : 0;
            break;
        case State::waiting:
        case State::sleep:
            display.screen = Screen::sleep_image;
            break;
        case State::playing:
        case State::paused:
        case State::disconnected:
            display.screen = Screen::track;
            display.badge = state_ == State::disconnected ? Badge::disconnected
                            : state_ == State::paused     ? Badge::paused
                                                          : Badge::none;
            display.low_battery = low_battery_;
            break;
    }
    return display;
}

bool Pin::refresh_now() {
    shown_ = wanted();
    due_ = false;
    return true;
}

// The low battery badge never asks for a refresh by itself: it waits for the next one.
bool Pin::refresh_after(uint32_t now, uint32_t delay) {
    Display target = wanted();
    target.low_battery = shown_.low_battery;
    due_ = !(target == shown_);
    due_at_ = now + delay;
    return false;
}

bool Pin::on_bundle(uint32_t, PlaybackState playback) {
    if (state_ == State::unpaired || state_ == State::sleep) return false;
    playback_ = playback;
    state_ = from_playback(playback);
    return refresh_now();
}

bool Pin::on_playback(uint32_t now, PlaybackState playback) {
    playback_ = playback;
    if (state_ != State::playing && state_ != State::paused) return false;
    state_ = from_playback(playback);
    return refresh_after(now, kPlaybackDelayMs);
}

bool Pin::on_link_lost(uint32_t now) {
    if (state_ != State::playing && state_ != State::paused) return false;
    state_ = State::disconnected;
    return refresh_after(now, kLinkLostDelayMs);
}

bool Pin::on_link_back(uint32_t now) {
    if (state_ != State::disconnected) return false;
    state_ = from_playback(playback_);
    return refresh_after(now, kLinkBackDelayMs);
}

bool Pin::on_battery(uint32_t, int percent) {
    low_battery_ = percent < kLowBatteryPercent;
    return false;
}

bool Pin::on_button(uint32_t now, Key key, bool pressed) {
    const int i = static_cast<int>(key);
    if (held_[i] == pressed) return false;
    held_[i] = pressed;
    pressed_at_[i] = now;
    if (held_[1] && held_[2]) both_held_at_ = now;
    if (!held_[0] && !held_[1] && !held_[2]) fired_ = false;
    return long_presses(now);
}

bool Pin::long_presses(uint32_t now) {
    if (fired_) return false;
    if (held_[0] && on_track(state_) && elapsed(now, pressed_at_[0], kSleepPressMs)) {
        fired_ = true;
        state_ = State::sleep;
        return refresh_now();
    }
    if (held_[1] && held_[2] && state_ != State::unpaired && state_ != State::sleep &&
        elapsed(now, both_held_at_, kErasePressMs)) {
        fired_ = true;
        state_ = State::unpaired;
        playback_ = PlaybackState::nothing_playing;
        return refresh_now();
    }
    if (held_[1] && state_ == State::unpaired && !window_open_ &&
        elapsed(now, pressed_at_[1], kPairingPressMs)) {
        fired_ = true;
        window_open_ = true;
        window_opened_at_ = now;
        failures_ = 0;
        has_passkey_ = false;
        return refresh_now();
    }
    return false;
}

bool Pin::close_window() {
    window_open_ = false;
    has_passkey_ = false;
    return refresh_now();
}

bool Pin::on_pairing_attempt(uint32_t, uint32_t passkey) {
    if (!window_open_) return false;
    has_passkey_ = true;
    passkey_ = passkey;
    return refresh_now();
}

bool Pin::on_pairing_failed(uint32_t) {
    if (!window_open_) return false;
    return ++failures_ >= kPairingAttempts && close_window();
}

bool Pin::on_paired(uint32_t) {
    if (!window_open_) return false;
    state_ = State::waiting;
    return close_window();
}

bool Pin::tick(uint32_t now) {
    if (window_open_ && elapsed(now, window_opened_at_, kPairingWindowMs)) return close_window();
    if (long_presses(now)) return true;
    if (due_ && static_cast<int32_t>(now - due_at_) >= 0) return refresh_now();
    return false;
}

}  // namespace npp
