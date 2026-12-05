// Copyright Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the license.txt file included.

#include <algorithm>
#include <array>
#include <atomic>
#include <utility>
#include <cstring>
#include <fstream>
#include <mutex>
#include <sstream>
#include <cryptopp/sha.h>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include "common/logging/log.h"
#include "common/settings.h"
#include "core/file_sys/bundled_mods.h"
#include "core/file_sys/ncch_container.h"
#include "core/loader/boot_code.h"

namespace FileSys::BundledMods {

namespace {

std::mutex mutex;
std::string root;
std::string notice;
std::atomic<u32> refresh_multiplier{1};

/// Where in the extended header the .bss size is (left out of the header's check: the mod
/// raises it itself)
constexpr std::size_t BSS_SIZE_OFFSET = 0x3C;

/// A whole file of the app's own storage: read directly, not through FileUtil, which on Android
/// takes every path for one in the user's folder
bool ReadWholeFile(const std::string& path, std::string& out) {
    std::ifstream file{path, std::ios::binary};
    if (!file) {
        return false;
    }
    std::ostringstream contents;
    contents << file.rdbuf();
    out = contents.str();
    return true;
}

std::string Trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

/// The key = value lines of a mod.ini (comments after ';' or '#')
std::vector<std::pair<std::string, std::string>> ReadIni(const std::string& text) {
    std::vector<std::pair<std::string, std::string>> values;
    std::istringstream lines{text};
    std::string line;
    while (std::getline(lines, line)) {
        line = line.substr(0, line.find_first_of(";#"));
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        values.emplace_back(Trim(line.substr(0, equals)), Trim(line.substr(equals + 1)));
    }
    return values;
}

std::string ExheaderHash(const ExHeader_Header& exheader) {
    std::array<u8, sizeof(ExHeader_Header)> bytes;
    std::memcpy(bytes.data(), &exheader, bytes.size());
    std::memset(bytes.data() + BSS_SIZE_OFFSET, 0, sizeof(u32));
    std::array<u8, CryptoPP::SHA256::DIGESTSIZE> digest;
    CryptoPP::SHA256().CalculateDigest(digest.data(), bytes.data(), bytes.size());
    std::string hex;
    for (const u8 b : digest) {
        hex += fmt::format("{:02x}", b);
    }
    return hex;
}

/// An IPS patch's records, without "PATCH" before them and "EOF" after (as
/// Loader::BootCode::IpsStretches reads them)
std::string IpsRecords(const std::string& ips) {
    if (ips.size() < 8 || ips.compare(0, 5, "PATCH") != 0) {
        return {};
    }
    std::size_t cursor = 5;
    while (cursor + 5 <= ips.size() && ips.compare(cursor, 3, "EOF") != 0) {
        const std::size_t length = static_cast<u8>(ips[cursor + 3]) << 8 |
                                   static_cast<u8>(ips[cursor + 4]);
        cursor += length == 0 ? 8 : 5 + length;
    }
    return ips.substr(5, std::min(cursor, ips.size()) - 5);
}

/// Whether two lists of stretches (offset, length) share a byte
bool Overlap(const std::vector<Loader::BootCode::Stretch>& a,
             const std::vector<Loader::BootCode::Stretch>& b) {
    for (const auto& [a_at, a_size] : a) {
        for (const auto& [b_at, b_size] : b) {
            if (a_at < b_at + b_size && b_at < a_at + a_size) {
                return true;
            }
        }
    }
    return false;
}

} // namespace

void SetRoot(std::string new_root) {
    std::scoped_lock lock{mutex};
    root = std::move(new_root);
    if (!root.empty() && root.back() != '/') {
        root += '/';
    }
}

Use Begin(u64 program_id, const ExHeader_Header& exheader) {
    std::scoped_lock lock{mutex};
    refresh_multiplier = 1;
    const std::string chosen = Settings::values.fps_mod.GetValue();
    if (chosen.empty() || root.empty()) {
        return {};
    }
    // (Updates are the game's title with 0xE in the high word: their header is another, so the
    // check below leaves the mod out for them)
    constexpr u64 UPDATE_MASK = 0x0000000e'00000000;
    const u64 title_id = (program_id & 0x000000ff'00000000) == UPDATE_MASK
                             ? program_id & ~UPDATE_MASK
                             : program_id;
    const std::string actual = ExheaderHash(exheader);

    // Each mod the setting names ("fps60+freecam"), in its order: what the ones taken so far
    // write, their records, the names of those taken, and why others were left out
    Use use;
    u32 refresh = 1;
    std::vector<Loader::BootCode::Stretch> written;
    std::string records;
    std::vector<std::string> names;
    std::vector<std::string> left_out;
    std::istringstream ids{chosen};
    std::string id;
    while (std::getline(ids, id, '+')) {
        if (id.empty()) {
            continue;
        }
        const std::string dir = fmt::format("{}{:016X}/{}/", root, title_id, id);
        std::string ini_text;
        if (!ReadWholeFile(dir + "mod.ini", ini_text)) {
            LOG_WARNING(Loader, "Built-in mod {} chosen for {:016X} is not there", id, title_id);
            continue;
        }
        std::string name = id;
        std::string expected;
        u32 bss = 0;
        u32 mod_refresh = 1;
        for (const auto& [key, value] : ReadIni(ini_text)) {
            if (key == "name") {
                name = value;
            } else if (key == "exheader") {
                expected = value;
            } else if (key == "bss") {
                bss = static_cast<u32>(std::stoul(value, nullptr, 0));
            } else if (key == "refresh") {
                mod_refresh =
                    std::clamp<u32>(static_cast<u32>(std::stoul(value, nullptr, 0)), 1, 2);
            }
        }
        if (expected.empty() || actual != expected) {
            LOG_WARNING(Loader,
                        "Built-in mod {} ({}) left out: made for another version of {:016X} "
                        "(header {}, the mod's {})",
                        id, name, title_id, actual, expected);
            left_out.push_back(fmt::format("{} was not used: it is for another version of this "
                                           "game (region, revision or update data).",
                                           name));
            continue;
        }
        std::string ips;
        ReadWholeFile(dir + "code.ips", ips);
        const auto stretches =
            Loader::BootCode::IpsStretches(std::vector<u8>(ips.begin(), ips.end()));
        if (Overlap(written, stretches)) {
            // (Two patches that write the same code: the second would undo some of the first)
            LOG_WARNING(Loader, "Built-in mod {} ({}) left out: it patches code that {} patches",
                        id, name, fmt::join(names, " + "));
            left_out.push_back(fmt::format("{} was not used: it changes the same code as {}.",
                                           name, fmt::join(names, " + ")));
            continue;
        }
        written.insert(written.end(), stretches.begin(), stretches.end());
        records += IpsRecords(ips);
        names.push_back(name);
        use.bss_size = std::max(use.bss_size, bss);
        refresh = std::max(refresh, mod_refresh);
        LOG_INFO(Loader, "Built-in mod {} ({}) for {:016X}: code patch {} bytes, .bss 0x{:X}", id,
                 name, title_id, ips.size(), bss);
    }
    if (!left_out.empty()) {
        notice = fmt::format("{}", fmt::join(left_out, " "));
    }
    if (names.empty()) {
        return {};
    }
    use.active = true;
    use.name = fmt::format("{}", fmt::join(names, " + "));
    if (!records.empty()) {
        const std::string ips = "PATCH" + records + "EOF";
        use.ips.assign(ips.begin(), ips.end());
    }
    refresh_multiplier = refresh;
    LOG_INFO(Loader, "Built-in mods for {:016X}: {} (code patch {} bytes, .bss 0x{:X}, {} Hz)",
             title_id, use.name, use.ips.size(), use.bss_size, 60 * refresh);
    return use;
}

u32 RefreshMultiplier() {
    return refresh_multiplier.load(std::memory_order_relaxed);
}

std::string TakeNotice() {
    std::scoped_lock lock{mutex};
    return std::exchange(notice, {});
}

void AddNotice(std::string text) {
    std::scoped_lock lock{mutex};
    notice = std::move(text);
}

} // namespace FileSys::BundledMods
