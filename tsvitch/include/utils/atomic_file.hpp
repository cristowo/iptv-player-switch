#pragma once

#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>

#include <borealis/core/logger.hpp>
#include <borealis/core/thread.hpp>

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

/// writeFileAtomic for a file that is saved often, also while a video plays: background leaves the UI thread free.
/// An older text never replaces a newer one. UI thread only.
inline void writeFileInOrder(const std::string& path, std::string text, bool background) {
    static std::mutex lock;
    static std::map<std::string, unsigned> newest;
    unsigned turn;
    {
        std::lock_guard<std::mutex> guard(lock);
        turn = ++newest[path];
    }
    auto write = [path, text = std::move(text), turn]() {
        std::lock_guard<std::mutex> guard(lock);
        if (turn != newest[path]) return;  // a later save has everything of this one
        if (!writeFileAtomic(path, text)) brls::Logger::error("Cannot write {}", path);
    };
    if (background)
        brls::async(write);
    else
        write();
}

/// Call before reading: finishes a writeFileAtomic that was cut between removing the old file and the rename
inline void recoverFile(const std::filesystem::path& path) {
    auto temp = path;
    temp += ".tmp";
    std::error_code ec;
    if (!std::filesystem::exists(path, ec) && std::filesystem::exists(temp, ec)) std::filesystem::rename(temp, path, ec);
}

}  // namespace tsvitch
