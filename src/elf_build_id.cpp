#include "elf_build_id.hpp"

#include <elf.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

std::optional<std::string> readElf32BuildId(const std::string& path)
{
    std::ifstream f(path, std::ios::binary);
    if (!f) return std::nullopt;

    Elf32_Ehdr eh{};
    if (!f.read(reinterpret_cast<char*>(&eh), sizeof(eh))) return std::nullopt;
    if (std::memcmp(eh.e_ident, ELFMAG, SELFMAG) != 0 || eh.e_ident[EI_CLASS] != ELFCLASS32) return std::nullopt;
    if (eh.e_phentsize != sizeof(Elf32_Phdr) || eh.e_phnum == 0 || eh.e_phnum > 64) return std::nullopt;

    std::vector<Elf32_Phdr> ph(eh.e_phnum);
    f.seekg(eh.e_phoff);
    if (!f.read(reinterpret_cast<char*>(ph.data()), static_cast<std::streamsize>(ph.size() * sizeof(Elf32_Phdr)))) {
        return std::nullopt;
    }

    for (const auto& p : ph) {
        if (p.p_type != PT_NOTE || p.p_filesz == 0 || p.p_filesz > 0x10000) continue;
        std::vector<unsigned char> buf(p.p_filesz);
        f.seekg(p.p_offset);
        if (!f.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()))) continue;

        std::size_t pos = 0;
        while (pos + sizeof(Elf32_Nhdr) <= buf.size()) {
            Elf32_Nhdr nh{};
            std::memcpy(&nh, buf.data() + pos, sizeof(nh));
            pos += sizeof(nh);
            const std::size_t nameSz = (nh.n_namesz + 3u) & ~3u;
            const std::size_t descSz = (nh.n_descsz + 3u) & ~3u;
            if (nameSz > buf.size() - pos || descSz > buf.size() - pos - nameSz) break;

            const bool isGnu = nh.n_namesz == 4 && std::memcmp(buf.data() + pos, "GNU", 4) == 0;
            if (isGnu && nh.n_type == NT_GNU_BUILD_ID) {
                std::string hex;
                char tmp[3];
                for (std::uint32_t i = 0; i < nh.n_descsz; ++i) {
                    std::snprintf(tmp, sizeof(tmp), "%02x", buf[pos + nameSz + i]);
                    hex += tmp;
                }
                return hex;
            }
            pos += nameSz + descSz;
        }
    }
    return std::nullopt;
}
