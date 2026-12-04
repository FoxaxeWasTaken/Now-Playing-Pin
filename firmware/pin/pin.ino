// The pin's Arduino sketch: the thin layer around the display, BLE, buttons and sleep
// (docs/firmware.md). Empty for now: it proves that the portable code builds for the board.
#include "framebuffer.h"

static npp::Framebuffer frame;

void setup() { frame.clear(); }

void loop() {}
