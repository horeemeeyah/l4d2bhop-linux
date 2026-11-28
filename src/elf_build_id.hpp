#pragma once

#include <optional>
#include <string>

// Reads the GNU build-id (hex string) from an ELF32 file on disk via its PT_NOTE segments.
std::optional<std::string> readElf32BuildId(const std::string& path);
