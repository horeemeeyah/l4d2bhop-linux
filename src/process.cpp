#include "process.hpp"

#include <sys/uio.h>
#include <signal.h>

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

std::optional<pid_t> findProcessByComm(const std::string& comm)
{
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator("/proc", ec)) {
        const std::string name = entry.path().filename().string();
        if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos) continue;

        std::ifstream f(entry.path() / "comm");
        std::string c;
        if (f && std::getline(f, c) && c == comm) {
            return static_cast<pid_t>(std::strtol(name.c_str(), nullptr, 10));
        }
    }
    return std::nullopt;
}

bool processAlive(pid_t pid)
{
    return ::kill(pid, 0) == 0 || errno == EPERM;
}

std::optional<ModuleInfo> findModule(pid_t pid, const std::string& pathSuffix)
{
    std::ifstream maps("/proc/" + std::to_string(pid) + "/maps");
    if (!maps) return std::nullopt;

    ModuleInfo mod;
    bool found = false;
    bool lastWasModule = false;
    std::string line;
    while (std::getline(maps, line)) {
        std::istringstream ss(line);
        std::string range, perms, offset, dev, inode, path;
        ss >> range >> perms >> offset >> dev >> inode;
        std::getline(ss >> std::ws, path);

        const auto dash = range.find('-');
        if (dash == std::string::npos) { lastWasModule = false; continue; }
        const auto lo = static_cast<std::uintptr_t>(std::stoull(range.substr(0, dash), nullptr, 16));
        const auto hi = static_cast<std::uintptr_t>(std::stoull(range.substr(dash + 1), nullptr, 16));

        // .bss lives in an anonymous mapping directly after the module's last file-backed mapping.
        if (found && lastWasModule && path.empty() && lo == mod.end) {
            mod.end = hi;
            continue;
        }

        if (path.size() < pathSuffix.size() ||
            path.compare(path.size() - pathSuffix.size(), pathSuffix.size(), pathSuffix) != 0) {
            lastWasModule = false;
            continue;
        }
        lastWasModule = true;

        const auto off = std::stoull(offset, nullptr, 16);

        if (!found) {
            if (off != 0) continue; // first mapping must be file offset 0 (the load base)
            mod.base = lo;
            mod.path = path;
            found = true;
        }
        if (path == mod.path && hi > mod.end) mod.end = hi;
    }
    if (!found) return std::nullopt;
    return mod;
}

bool readRemote(pid_t pid, std::uintptr_t addr, void* out, std::size_t size)
{
    iovec local{out, size};
    iovec remote{reinterpret_cast<void*>(addr), size};
    const ssize_t n = ::process_vm_readv(pid, &local, 1, &remote, 1, 0);
    return n == static_cast<ssize_t>(size);
}

bool writeRemote(pid_t pid, std::uintptr_t addr, const void* in, std::size_t size)
{
    iovec local{const_cast<void*>(in), size};
    iovec remote{reinterpret_cast<void*>(addr), size};
    const ssize_t n = ::process_vm_writev(pid, &local, 1, &remote, 1, 0);
    return n == static_cast<ssize_t>(size);
}
