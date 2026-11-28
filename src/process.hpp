#pragma once

#include <sys/types.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

struct ModuleInfo {
    std::uintptr_t base = 0;
    std::uintptr_t end  = 0;   // end of the highest mapping of this file
    std::string    path;
};

std::optional<pid_t> findProcessByComm(const std::string& comm);
bool processAlive(pid_t pid);
std::optional<ModuleInfo> findModule(pid_t pid, const std::string& pathSuffix);

// Whole-or-nothing remote memory access. Partial transfer == failure.
bool readRemote(pid_t pid, std::uintptr_t addr, void* out, std::size_t size);
bool writeRemote(pid_t pid, std::uintptr_t addr, const void* in, std::size_t size);

template <typename T>
std::optional<T> readValue(pid_t pid, std::uintptr_t addr)
{
    T v{};
    if (!readRemote(pid, addr, &v, sizeof(T))) return std::nullopt;
    return v;
}

template <typename T>
bool writeValue(pid_t pid, std::uintptr_t addr, const T& v)
{
    return writeRemote(pid, addr, &v, sizeof(T));
}
