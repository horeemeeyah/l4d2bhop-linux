#include "input.hpp"

#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <climits>
#include <filesystem>
#include <string>

namespace fs = std::filesystem;

namespace {
constexpr std::size_t kBitsPerLong = sizeof(unsigned long) * CHAR_BIT;

bool testBit(const unsigned long* bits, int bit)
{
    return (bits[bit / kBitsPerLong] >> (bit % kBitsPerLong)) & 1ul;
}
} // namespace

KeyWatcher::KeyWatcher(int keyCode) : keyCode_(keyCode)
{
    std::error_code ec;
    for (const auto& e : fs::directory_iterator("/dev/input", ec)) {
        const std::string name = e.path().filename().string();
        if (name.rfind("event", 0) != 0) continue;

        const int fd = ::open(e.path().c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;

        unsigned long keyBits[(KEY_MAX + kBitsPerLong) / kBitsPerLong] = {};
        if (::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keyBits)), keyBits) < 0 || !testBit(keyBits, keyCode_)) {
            ::close(fd);
            continue;
        }
        fds_.push_back(fd);
        down_.push_back(false);
    }
}

KeyWatcher::~KeyWatcher()
{
    for (int fd : fds_) ::close(fd);
}

void KeyWatcher::pump()
{
    for (std::size_t i = 0; i < fds_.size(); ++i) {
        input_event ev{};
        while (::read(fds_[i], &ev, sizeof(ev)) == static_cast<ssize_t>(sizeof(ev))) {
            if (ev.type != EV_KEY || ev.code != keyCode_) continue;
            const bool nowDown = ev.value != 0; // 1 press, 2 repeat, 0 release
            if (nowDown != down_[i]) {
                down_[i] = nowDown;
                heldCount_ += nowDown ? 1 : -1;
            }
        }
    }
}
