#include "core/HistoryManager.hpp"
#include "utils/config_helper.hpp"
#include "utils/atomic_file.hpp"
#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

HistoryManager::HistoryManager(const std::filesystem::path& dataDir) : file_{dataDir / "history.json"} { load(); }

HistoryManager* HistoryManager::get() {
    const std::string path = ProgramConfig::instance().getConfigDir();
    brls::Logger::debug("HistoryManager path: {}", path);
    static HistoryManager instance(path);
    return &instance;
}

/// A series itself is not watched: its episodes go to the history
static bool isSeriesPage(const tsvitch::LiveM3u8& item) { return item.url.rfind("xtream-series://", 0) == 0; }

void HistoryManager::add(const tsvitch::LiveM3u8& channel, bool background) {
    if (isSeriesPage(channel)) return;
    // The same video only once; ids repeat across channels, movies and episodes, urls do not
    ring_.erase(
        std::remove_if(ring_.begin(), ring_.end(), [&](const tsvitch::LiveM3u8& c) { return c.url == channel.url; }),
        ring_.end());
    // Inserisci in testa
    ring_.push_front(channel);
    // Mantieni solo MAX_ITEMS elementi
    while (ring_.size() > MAX_ITEMS) ring_.pop_back();
    save(background);
}

std::deque<tsvitch::LiveM3u8> HistoryManager::recent(std::size_t limit) const {
    return {ring_.begin(), ring_.begin() + std::min(limit, ring_.size())};
}

void HistoryManager::clearByType(int type) {
    removeIf([type](const tsvitch::LiveM3u8& c) { return c.type == type; });
}

void HistoryManager::remove(const std::string& url) {
    removeIf([&url](const tsvitch::LiveM3u8& c) { return c.url == url; });
}

void HistoryManager::removeIf(const std::function<bool(const tsvitch::LiveM3u8&)>& match) {
    ring_.erase(std::remove_if(ring_.begin(), ring_.end(), match), ring_.end());
    save();
}

void HistoryManager::clearAll() {
    ring_.clear();
    save();
}

void HistoryManager::save(bool background) const {
    changeCount++;
    json j = ring_;
    tsvitch::writeFileInOrder(file_.string(), j.dump(2), background);
}

void HistoryManager::load() {
    tsvitch::recoverFile(file_);
    std::ifstream in{file_};
    if (!in) return;
    json j = json::parse(in, nullptr, false);
    if (!j.is_array()) return;  // a damaged file starts an empty history
    try {
        ring_ = j.get<decltype(ring_)>();
    } catch (const std::exception& e) {
        brls::Logger::error("HistoryManager: damaged history: {}", e.what());
        ring_.clear();
        return;
    }
    // Series pages saved by older versions
    ring_.erase(std::remove_if(ring_.begin(), ring_.end(), isSeriesPage), ring_.end());
    while (ring_.size() > MAX_ITEMS) ring_.pop_back();
}
