#pragma once

#include <filesystem>
#include <fstream>
#include <string>

namespace tsvitch {

/// Writes a small file so that a power cut leaves the old or the new one, never half of it.
/// The Switch cannot rename over an existing file, so there is a moment with only the .tmp: see recoverFile.
inline bool writeFileAtomic(const std::filesystem::path& path, const std::string& text) {
    auto temp = path;
    temp += ".tmp";
    std::error_code ec;
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.close();
        if (!out) {
            std::filesystem::remove(temp, ec);  // card full or removed: the old file stays
            return false;
        }
    }
    std::filesystem::remove(path, ec);
    std::filesystem::rename(temp, path, ec);
    return !ec;
}

/// Call before reading: finishes a writeFileAtomic that was cut between removing the old file and the rename
inline void recoverFile(const std::filesystem::path& path) {
    auto temp = path;
    temp += ".tmp";
    std::error_code ec;
    if (!std::filesystem::exists(path, ec) && std::filesystem::exists(temp, ec)) std::filesystem::rename(temp, path, ec);
}

}  // namespace tsvitch
