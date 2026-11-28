#pragma once

#include <vector>

// Watches every evdev keyboard-like device for one key code (linux/input-event-codes.h).
// Reads /dev/input/event*, so it needs root or membership in the "input" group.
// Works the same on X11 and Wayland because it sits below the display server.
class KeyWatcher {
public:
    explicit KeyWatcher(int keyCode);
    ~KeyWatcher();
    KeyWatcher(const KeyWatcher&) = delete;
    KeyWatcher& operator=(const KeyWatcher&) = delete;

    bool ok() const { return !fds_.empty(); }
    void pump();                 // non-blocking: drain pending events
    bool held() const { return heldCount_ > 0; }

private:
    int keyCode_;
    std::vector<int> fds_;
    std::vector<bool> down_;
    int heldCount_ = 0;
};
