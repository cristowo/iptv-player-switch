#pragma once
#include <deque>
#include <filesystem>
#include <functional>
#include <string>
#include <nlohmann/json.hpp>
#include "api/tsvitch/result/home_live_result.h" // aggiungi questo include per LiveM3u8

class HistoryManager {
public:
    explicit HistoryManager(const std::filesystem::path& dataDir);

    // Salva l'intero oggetto canale
    // background: the file is written off the UI thread (while a video plays)
    void add(const tsvitch::LiveM3u8& channel, bool background = false);

    // Restituisce gli ultimi X canali completi (default: 10)
    std::deque<tsvitch::LiveM3u8> recent(std::size_t limit = 10) const;

    void save(bool background = false) const;
    void load();

    // Remove do histórico as entradas do tipo informado (0=live, 1=filme, 2=série)
    void clearByType(int type);
    // Remove todo o histórico
    void clearAll();

    // Removes one video from the history
    void remove(const std::string& url);
    // Removes the videos that match
    void removeIf(const std::function<bool(const tsvitch::LiveM3u8&)>& match);

    // Grows with every change (screens built from the history look at it)
    unsigned changes() const { return changeCount; }

    //get istantance
     static HistoryManager* get();

private:
    std::filesystem::path file_;
    std::deque<tsvitch::LiveM3u8> ring_; // cambia il tipo da string a LiveM3u8
    // Enough for the series screens to find the episode watched last
    static constexpr std::size_t MAX_ITEMS = 100;
    mutable unsigned changeCount = 0;
};