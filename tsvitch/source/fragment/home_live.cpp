#include <utility>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <cpr/async.h>
#include <borealis/core/touch/tap_gesture.hpp>
#include <borealis/views/dialog.hpp>
#include <borealis/core/thread.hpp>
#include <borealis/views/applet_frame.hpp>
#include <borealis/views/tab_frame.hpp>

#include "fragment/home_live.hpp"
#include "view/recycling_grid.hpp"
#include "view/video_card.hpp"
#include "view/grid_dropdown.hpp"
#include "utils/image_helper.hpp"
#include "utils/activity_helper.hpp"
#include "activity/live_player_activity.hpp"
#include "view/custom_button.hpp"

#include "core/HistoryManager.hpp"
#include "core/FavoriteManager.hpp"
#include "core/ChannelManager.hpp"
#include "utils/stream_helper.hpp"

#include "utils/config_helper.hpp"
#include "utils/text_fold.hpp"
#include "utils/video_download.hpp"
#include "utils/xtream_account.hpp"
#include "core/XtreamStore.hpp"
#include "core/Catalog.hpp"
#include "api/tmdb.hpp"
#include "utils/discover.hpp"
#include "view/discover_views.hpp"
#include "tsvitch.h"

#include <borealis/core/box.hpp>
#include <borealis/core/i18n.hpp>
#include <borealis/views/label.hpp>

using namespace brls::literals;

// Sentinel scheme for series items (must match the one used in the API)
static const std::string XTREAM_SERIES_SCHEME = "xtream-series://";
class DynamicGroupChannels : public RecyclingGridItem {
public:
    explicit DynamicGroupChannels(const std::string& xml) {
        this->inflateFromXMLRes(xml);
        auto theme    = brls::Application::getTheme();
        selectedColor = theme.getColor("color/tsvitch");
        fontColor     = theme.getColor("brls/text");
    }

    void setTitle(const std::string& title) { this->labelTitle->setText(title); }

    void setSelected(bool selected) { this->labelTitle->setTextColor(selected ? selectedColor : fontColor); }

    void prepareForReuse() override {
        this->labelTitle->setText("");
        this->labelTitle->setTextColor(fontColor);
    }

    void cacheForReuse() override {}

    static RecyclingGridItem* create(const std::string& xml = "xml/views/group_channel_dynamic.xml") {
        return new DynamicGroupChannels(xml);
    }

private:
    BRLS_BIND(brls::Label, labelTitle, "title");
    NVGcolor selectedColor{};
    NVGcolor fontColor{};
};

class DataSourceUpList : public RecyclingGridDataSource {
public:
    using OnGroupSelected = std::function<void(const std::string&)>;
    explicit DataSourceUpList(std::vector<std::string> result, OnGroupSelected cb = nullptr)
        : list(std::move(result)), onGroupSelected(cb) {}

    RecyclingGridItem* cellForRow(RecyclingGrid* recycler, size_t index) override {
        DynamicGroupChannels* item = (DynamicGroupChannels*)recycler->dequeueReusableCell("Cell");
        item->setTitle(this->list[index]);
        item->setSelected(index == selectedIndex);  // Imposta sempre la selezione!
        return item;
    }

    size_t getItemCount() override { return list.size(); }

    // Highlights a row without selecting it (the caller shows its content)
    void markSelected(size_t index) { selectedIndex = index; }

    void setSelectedIndex(RecyclingGrid* recycler, size_t index) {
        brls::Logger::debug("setSelectedIndex: {}", index);
        if (index >= list.size()) return;
        selectedIndex = index;
        auto* item    = dynamic_cast<DynamicGroupChannels*>(recycler->getGridItemByIndex(index));
        if (!item) return;
        item->setSelected(true);

        // Salva l'indice selezionato
        ProgramConfig::instance().setSettingItem(SettingItem::GROUP_SELECTED_INDEX, static_cast<int>(index));

        if (onGroupSelected) onGroupSelected(list[index]);
    }

    void onItemSelected(RecyclingGrid* recycler, size_t index) override {
        brls::Logger::debug("onItemSelected: {}", index);
        std::vector<RecyclingGridItem*>& items = recycler->getGridItems();
        for (auto& i : items) {
            auto* cell = dynamic_cast<DynamicGroupChannels*>(i);
            if (cell) cell->setSelected(false);
        }

        selectedIndex = index;

        auto* item = dynamic_cast<DynamicGroupChannels*>(recycler->getGridItemByIndex(index));
        if (!item) return;
        item->setSelected(true);

        // Salva l'indice selezionato
        ProgramConfig::instance().setSettingItem(SettingItem::GROUP_SELECTED_INDEX, static_cast<int>(index));

        if (onGroupSelected) onGroupSelected(list[index]);
    }

    void appendData(const std::vector<std::string>& data) {
        this->list.insert(this->list.end(), data.begin(), data.end());
    }

    void clearData() override { this->list.clear(); }

    const std::string& getGroupNameByIndex(size_t index) const {
        static std::string empty;
        if (index < list.size()) return list[index];
        return empty;
    }

private:
    std::vector<std::string> list;
    size_t selectedIndex = -1;
    OnGroupSelected onGroupSelected;
};

const std::string GridMainAreaCellContentXML = R"xml(
<brls:Box
        width="auto"
        height="@style/brls/sidebar/item_height"
        focusable="true"
        paddingTop="12.5"
        paddingBottom="12.5"
        alignItems="center">

    <brls:Image
        id="area/avatar"
        scalingType="fill"
        cornerRadius="4"
        marginLeft="10"
        marginRight="10"
        width="40"
        height="40"/>

    <brls:Label
            id="area/title"
            width="auto"
            height="auto"
            grow="1"
            fontSize="22" />

</brls:Box>
)xml";

class GridMainAreaCell : public RecyclingGridItem {
public:
    GridMainAreaCell() { this->inflateFromXMLString(GridMainAreaCellContentXML); }

    void setData(const std::string& name, const std::string& pic) {
        this->title->setText(name);
        this->title->setTextColor(fontColor);

        if (pic.empty()) {
            this->image->setImageFromRes("pictures/22_open.png");
        } else {
            ImageHelper::with(image)->load(pic + ImageHelper::face_ext);
        }
    }

    void setSelected(bool value) { this->title->setTextColor(value ? selectedColor : fontColor); }

    void prepareForReuse() override {
        this->image->setImageFromRes("pictures/video-card-bg.png");
        this->title->setText("");
        this->title->setTextColor(fontColor);
    }

    void cacheForReuse() override { ImageHelper::clear(this->image); }

    static RecyclingGridItem* create() { return new GridMainAreaCell(); }

protected:
    BRLS_BIND(brls::Label, title, "area/title");
    BRLS_BIND(brls::Image, image, "area/avatar");

    NVGcolor selectedColor = brls::Application::getTheme().getColor("color/tsvitch");
    NVGcolor fontColor     = brls::Application::getTheme().getColor("brls/text");
};

class DataSourceLiveVideoList : public RecyclingGridDataSource {
public:
    // showGroup: category tag under each channel (for lists that mix categories: "All", search results)
    explicit DataSourceLiveVideoList(tsvitch::LiveM3u8ListResult result, bool showGroup = true)
        : videoList(std::move(result)), showGroup(showGroup) {}
    RecyclingGridItem* cellForRow(RecyclingGrid* recycler, size_t index) override {
        tsvitch::LiveM3u8& r = this->videoList[index];
        // Movies and series use the big poster card
        bool poster = r.type == 1 || r.type == 2;
        auto* item  = (RecyclingGridItemLiveVideoCard*)recycler->dequeueReusableCell(poster ? "Poster" : "Cell");
        item->setChannel(r, showGroup);
        return item;
    }

    size_t getItemCount() override { return videoList.size(); }

    void onItemSelected(RecyclingGrid* recycler, size_t index) override {
        const tsvitch::LiveM3u8& item = videoList[index];
        // Movies and series open their information screen (series items carry a sentinel url)
        if (item.type == 1 || item.url.rfind(XTREAM_SERIES_SCHEME, 0) == 0) {
            Intent::openXtreamDetail(item, [recycler]() { RecyclingGridItemLiveVideoCard::refreshWatchStates(recycler); });
            return;
        }
        // Não registra no histórico conteúdo de categoria adulta (privacidade)
        if (!ProgramConfig::instance().isAdultCategory(item.groupTitle)) {
            HistoryManager::get()->add(item);
        }
        Intent::openLive(videoList, index, [recycler]() { recycler->reloadWithFocus(LiveActivity::lastPlayedIndex()); });
    }

    void appendData(const tsvitch::LiveM3u8ListResult& data) {
        this->videoList.insert(this->videoList.end(), data.begin(), data.end());
    }

    void clearData() override { this->videoList.clear(); }

private:
    tsvitch::LiveM3u8ListResult videoList;
    bool showGroup = true;
};

static const std::string UNCATEGORIZED = "Uncategorized";
static constexpr size_t RECENT_LIMIT   = 300;  // items in the virtual "Recently added" category

static const std::string& groupOf(const tsvitch::LiveM3u8& item) {
    return item.groupTitle.empty() ? UNCATEGORIZED : item.groupTitle;
}

static std::string allGroupLabel() { return "tsvitch/xtream/group/all"_i18n; }
static std::string recentGroupLabel() { return "tsvitch/xtream/group/recent"_i18n; }
static std::string genresGroupLabel() { return "tsvitch/xtream/group/genres"_i18n; }

/// The genre tiles of the movie or series list: a tile opens every title of that genre
class DataSourceGenreTiles : public RecyclingGridDataSource {
public:
    explicit DataSourceGenreTiles(std::vector<tsvitch::discover::Collection> tiles) : tiles(std::move(tiles)) {}

    RecyclingGridItem* cellForRow(RecyclingGrid* recycler, size_t index) override {
        auto* cell = (GenreGridCell*)recycler->dequeueReusableCell("Genre");
        cell->setGenre(tiles[index]);
        return cell;
    }

    size_t getItemCount() override { return tiles.size(); }

    void onItemSelected(RecyclingGrid* recycler, size_t index) override {
        Intent::openDiscoverList(tiles[index].id, tiles[index].title);
    }

    void clearData() override { tiles.clear(); }

private:
    std::vector<tsvitch::discover::Collection> tiles;
};

namespace {
// The HomeLive that receives the list download states (one home screen at a time)
HomeLive* loadObserverOwner = nullptr;
}  // namespace

HomeLive::HomeLive() {
    loadObserverOwner = this;
    CLIENT::setXtreamLoadObserver([this](const tsvitch::XtreamLoadState& state) { this->onXtreamLoad(state); });
    this->inflateFromXMLRes("xml/fragment/home_live.xml");
    brls::Logger::info("Fragment HomeLive: constructor called");

    // Inizializza il flag di validità
    validityFlag = std::make_shared<std::atomic<bool>>(true);

    // Sottoscrivi all'evento di uscita per cancellare tutti i task asincroni
    exitEventSubscription = brls::Application::getExitEvent()->subscribe([this]() {
        brls::Logger::info("HomeLive: Exit event received, canceling all async operations");
        if (validityFlag) {
            validityFlag->store(false);
        }
    });
    hasExitSubscription = true;

    recyclingGrid->registerCell("Cell", []() { return RecyclingGridItemLiveVideoCard::create(); });
    recyclingGrid->registerCell("Poster", []() { return RecyclingGridItemLiveVideoCard::createPoster(); });
    recyclingGrid->registerCell("Genre", []() { return GenreGridCell::create(); });

    // The genre tiles wait for the catalogue when it was not read yet
    auto genresValid    = validityFlag;
    catalogSubscription = Catalog::instance().getChangedEvent()->subscribe([this, genresValid]() {
        if (genresValid->load() && waitingGenres) this->showGenreTiles();
    });

    upRecyclingGrid->registerCell("Cell", []() { return DynamicGroupChannels::create(); });

    // Down from the chips goes to the list, not to the categories
    body->setDefaultFocusedIndex(1);

    // The chips above the list pick what it shows; L and R do the same from anywhere on this screen
    int type = 0;
    for (CustomButton* chip : {(CustomButton*)typeLive, (CustomButton*)typeMovies, (CustomButton*)typeSeries}) {
        chip->registerClickAction([this, type](brls::View*) { this->showType(type); return true; });
        chip->addGestureRecognizer(new brls::TapGestureRecognizer(chip));
        type++;
    }
    this->registerAction("", brls::BUTTON_LB, [this](brls::View*) { this->stepType(-1); return true; }, true);
    this->registerAction("", brls::BUTTON_RB, [this](brls::View*) { this->stepType(1); return true; }, true);

    setupButton->registerClickAction([this](brls::View*) {
        // This button is hidden once there is an account
        Intent::openSettings([this]() {
            if (hasSource) this->focusContent();
        });
        return true;
    });
    setupButton->addGestureRecognizer(new brls::TapGestureRecognizer(setupButton));

    // The search in the three lists at once
    searchAllBox->setChecked(ProgramConfig::instance().getBoolOption(SettingItem::SEARCH_EVERYWHERE));
    searchAllButton->registerClickAction([this](brls::View*) {
        bool all = !searchAllBox->getChecked();
        searchAllBox->setChecked(all);
        ProgramConfig::instance().setSettingItem(SettingItem::SEARCH_EVERYWHERE, all);
        this->updateActionLabels();
        // Results are on the screen: look for the same text in the other lists too
        if (all && isSearchActive) this->filter(lastSearch);
        return true;
    });
    searchAllButton->addGestureRecognizer(new brls::TapGestureRecognizer(searchAllButton));

    // Botão de atualizar (limpa o cache do modo atual e recarrega do servidor)
    refreshButton->registerClickAction([this](brls::View*) { this->refreshCurrent(); return true; });
    refreshButton->addGestureRecognizer(new brls::TapGestureRecognizer(refreshButton));

    // Sort button (movies and series)
    sortMode = ProgramConfig::instance().getSettingItem(SettingItem::XTREAM_SORT_MODE, 0);
    sortButton->registerClickAction([this](brls::View*) { this->pickSort(); return true; });
    sortButton->addGestureRecognizer(new brls::TapGestureRecognizer(sortButton));

    // The search box opens the keyboard (Y does the same)
    searchField->registerClickAction([this](brls::View*) { this->search(); return true; });
    searchField->addGestureRecognizer(new brls::TapGestureRecognizer(searchField));

    // The address or the account changed: nothing of the old one is valid any more
    auto reloadOnSourceChange = [this]() {
        ChannelManager::get()->remove();
        sourceSerial++;
        fetchingTypes.clear();
        foregroundFetches.clear();
        lastLoadState.clear();
        waitingType = -1;
        contentCache.clear();
        lastGroup.clear();
        currentGroups.clear();
        channelsList.clear();
        XtreamStore::clear();
        Catalog::instance().reset();
        ProgramConfig::instance().setSettingItem(SettingItem::GROUP_SELECTED_INDEX, -1);
        this->start();
    };
    OnM3U8UrlChanged.subscribe(reloadOnSourceChange);
    OnIPTVModeChanged.subscribe(reloadOnSourceChange);
    OnXtreamChanged.subscribe([reloadOnSourceChange](const XtreamData&) { reloadOnSourceChange(); });

    this->start();
    // Reminder before the subscription ends (the server is asked at most once a day)
    if (isXtreamMode && hasSource) brls::delay(6000, []() { tsvitch::checkXtreamExpiry(); });
}

void HomeLive::start() {
    auto& conf   = ProgramConfig::instance();
    isXtreamMode = conf.getSettingItem(SettingItem::IPTV_MODE, 0) == 1;
    hasSource    = isXtreamMode ? !conf.getXtreamServerUrl().empty() && !conf.getXtreamUsername().empty() &&
                                   !conf.getXtreamPassword().empty()
                                : !conf.getM3U8Url().empty();
    xtreamLoadSerial++;
    this->hideLoading();
    auto shown = [](bool value) { return value ? brls::Visibility::VISIBLE : brls::Visibility::GONE; };
    header->setVisibility(shown(hasSource));
    body->setVisibility(shown(hasSource));
    setupBox->setVisibility(shown(!hasSource));
    typeBox->setVisibility(shown(isXtreamMode));
    searchAllButton->setVisibility(shown(isXtreamMode));
    sortButton->setVisibility(brls::Visibility::GONE);
    // Without an address there is nothing to ask for: it used to end in a "Network Error" on the first start
    if (!hasSource) return;

    if (isXtreamMode) {
        this->enterContentType(conf.getXtreamContentType(), conf.getSettingItem(SettingItem::GROUP_SELECTED_INDEX, -1));
        // Lists never downloaded before are fetched while the user looks at the first one
        prefetchStarted = false;
        this->schedulePrefetch();
        return;
    }

    // M3U8: skeleton + smart cache (original behavior)
    brls::Logger::debug("HomeLive: M3U8 mode, using intelligent caching");
    globalSearch   = false;
    isSearchActive = false;
    this->leaveLists();
    recyclingGrid->showSkeleton();
    this->showGroups(false);
    isInitialLoadInProgress = true;
    focusGridOnNextList     = true;

    brls::Threading::async([this, validityFlag = this->validityFlag] {
        if (!validityFlag || !validityFlag->load()) return;

        auto cachedChannels = ChannelManager::get()->loadIfValid();
        brls::Logger::info("HomeLive: Smart cache check completed, found {} channels", cachedChannels.size());

        brls::sync([this, cachedChannels, validityFlag]() {
            if (!validityFlag || !validityFlag->load()) return;
            isInitialLoadInProgress = false;
            if (isXtreamMode) return;

            if (!cachedChannels.empty()) {
                this->onLiveList(cachedChannels, false);
            } else {
                this->requestLiveList();
            }
        });
    });
}

void HomeLive::showType(int contentType) {
    if (globalSearch)
        this->showSearchResults(contentType);
    else if (contentType == currentLoadType && !channelsList.empty())
        this->focusContent();
    else
        this->enterContentType(contentType);
}

void HomeLive::stepType(int step) {
    if (!isXtreamMode || !hasSource) return;
    int next = currentLoadType + step;
    if (next < 0 || next > 2) {
        if (auto* focus = brls::Application::getCurrentFocus())
            focus->shakeHighlight(step < 0 ? brls::FocusDirection::LEFT : brls::FocusDirection::RIGHT);
        return;
    }
    this->showType(next);
}

void HomeLive::showGroups(bool visible, const std::string& searchInfo) {
    upRecyclingGrid->setVisibility(visible ? brls::Visibility::VISIBLE : brls::Visibility::GONE);
    searchInfoLabel->setText(searchInfo);
}

void HomeLive::updateChips() {
    static const char* const names[] = {"tsvitch/xtream/content/live", "tsvitch/xtream/content/movies",
                                        "tsvitch/xtream/content/series"};
    CustomButton* chips[]            = {typeLive, typeMovies, typeSeries};
    for (int type = 0; type < 3; type++) {
        std::string text = brls::getStr(names[type]);
        auto results     = globalResults.find(type);
        if (globalSearch && results != globalResults.end()) text += fmt::format(" ({})", results->second.size());
        ((brls::Label*)chips[type]->getChildren()[0])->setText(text);
        chips[type]->setChosen(type == currentLoadType);
    }
    // Coming up from the list, the focus goes to the chip of what is shown
    typeBox->setLastFocusedView(chips[currentLoadType]);
    header->setLastFocusedView(typeBox);
    sortButton->setVisibility(currentLoadType == 0 ? brls::Visibility::GONE : brls::Visibility::VISIBLE);
}

void HomeLive::enterContentType(int contentType, int groupIndex) {
    brls::Logger::info("HomeLive: entering Xtream content type {}", contentType);
    this->hideLoading();
    if (!currentGroups.empty())
        lastGroup[currentLoadType] = ProgramConfig::instance().getSettingItem(SettingItem::GROUP_SELECTED_INDEX, 0);
    currentGroups.clear();
    globalSearch = false;
    globalResults.clear();
    searchSerial++;
    waitingGenres = false;

    ProgramConfig::instance().setXtreamContentType(contentType);
    currentLoadType = contentType;
    this->updateActionLabels();
    this->updateSortLabel();
    this->updateChips();

    // Live TV opens its first real category (after "All"); movies and series open "Recently added"
    if (groupIndex < 0) {
        auto last  = lastGroup.find(contentType);
        groupIndex = last != lastGroup.end() ? last->second : contentType == 0 ? 1 : 0;
    }
    ProgramConfig::instance().setSettingItem(SettingItem::GROUP_SELECTED_INDEX, groupIndex);
    channelsList.clear();
    isSearchActive      = false;
    selectedGroupIndex  = 0;
    focusGridOnNextList = true;

    this->leaveLists();
    this->loadXtreamContent(contentType, false);
}

void HomeLive::loadXtreamContent(int contentType, bool forceNetwork) {
    int serial = ++xtreamLoadSerial;
    // A download the user started (first load, refresh) still runs: wait for it with the card instead of
    // showing the older list from the SD card
    if (!forceNetwork && fetchingTypes.count(contentType) && foregroundFetches.count(contentType)) {
        recyclingGrid->showSkeleton();
        this->showGroups(false);
        this->fetchXtreamContent(contentType, serial, false);
        return;
    }
    if (!forceNetwork) {
        auto cached = contentCache.find(contentType);
        if (cached != contentCache.end() && !cached->second.empty()) {
            brls::Logger::info("HomeLive: content type {} from memory ({} items)", contentType, cached->second.size());
            this->onLiveList(cached->second, false);
            return;
        }
    }

    recyclingGrid->showSkeleton();
    this->showGroups(false);
    if (forceNetwork) {
        this->fetchXtreamContent(contentType, serial, false);
        return;
    }

    // The list saved on the SD card is read off the UI thread
    auto isValid = validityFlag;
    cpr::async([this, contentType, serial, isValid]() {
        auto list       = std::make_shared<tsvitch::LiveM3u8ListResult>();
        int64_t savedAt = 0;
        bool found      = XtreamStore::load(contentType, *list, savedAt);
        bool upgrade    = found && XtreamStore::needsUpgrade(contentType);
        brls::sync([this, contentType, serial, isValid, list, found, savedAt, upgrade]() {
            if (!isValid->load() || serial != xtreamLoadSerial) return;
            if (!found || list->empty()) {
                this->fetchXtreamContent(contentType, serial, false);
                return;
            }
            this->onLiveList(std::move(*list), false);
            // An old list stays usable while a fresh one is downloaded for the next visit (a list saved by an older
            // version too: it has no TMDB ids for the discovery screen), unless lists refresh only by hand
            bool autoRefresh = ProgramConfig::instance().getSettingItem(SettingItem::XTREAM_AUTO_REFRESH, 0) != 2;
            if (XtreamStore::isStale(savedAt) || (upgrade && autoRefresh))
                this->fetchXtreamContent(contentType, serial, true);
        });
    });
}

void HomeLive::fetchXtreamContent(int contentType, int serial, bool background) {
    if (fetchingTypes.count(contentType)) {
        // Already downloading (prefetch or refresh): the screen shows that result when it arrives
        if (!background) {
            waitingType   = contentType;
            waitingSerial = serial;
            foregroundFetches.insert(contentType);
            this->showLoading(contentType);
        }
        return;
    }
    fetchingTypes.insert(contentType);
    lastLoadState.erase(contentType);
    if (!background) {
        foregroundFetches.insert(contentType);
        this->showLoading(contentType);
    }

    auto isValid = validityFlag;
    int source   = sourceSerial;
    // Whether the screen still shows this content type and asked for this download (or waits for it)
    auto wanted = [this, contentType, serial, background]() {
        bool waited = waitingType == contentType && waitingSerial == xtreamLoadSerial;
        if (waited) waitingType = -1;
        bool onScreen = currentLoadType == contentType && !globalSearch;
        return onScreen && ((serial == xtreamLoadSerial && !background) || waited);
    };
    auto onDone = [this, contentType, wanted, isValid, source](tsvitch::LiveM3u8ListResult result) {
        // The account changed in the meantime: this is the list of the old one
        if (!isValid->load() || source != sourceSerial) return;
        fetchingTypes.erase(contentType);
        foregroundFetches.erase(contentType);
        lastLoadState.erase(contentType);
        if (loadingType == contentType) this->hideLoading();
        if (!result.empty()) {
            auto toSave = std::make_shared<tsvitch::LiveM3u8ListResult>(result);
            cpr::async([contentType, toSave]() { XtreamStore::save(contentType, *toSave); });
            // The discovery screen uses the new movies and series too
            Catalog::instance().update(contentType, toSave);
        }
        if (!wanted()) {
            // Not on screen (or a background download): keep it for the next visit
            if (!result.empty()) contentCache[contentType] = std::move(result);
            return;
        }
        this->onLiveList(std::move(result), false);
    };
    auto onFail = [this, contentType, wanted, isValid, source](const std::string& error, int) {
        if (!isValid->load() || source != sourceSerial) return;
        fetchingTypes.erase(contentType);
        foregroundFetches.erase(contentType);
        lastLoadState.erase(contentType);
        if (loadingType == contentType) this->hideLoading();
        if (wanted()) this->onError(error);
    };

    if (contentType == 2)
        CLIENT::get_xtream_series(onDone, onFail);
    else if (contentType == 1)
        CLIENT::get_xtream_vod(onDone, onFail);
    else
        CLIENT::get_xtream_channels(onDone, onFail);
}

void HomeLive::showLoading(int contentType) {
    loadingType     = contentType;
    const char* key = contentType == 2   ? "tsvitch/xtream/loading/title/series"
                      : contentType == 1 ? "tsvitch/xtream/loading/title/movies"
                                         : "tsvitch/xtream/loading/title/live";
    loadingTitle->setText(brls::getStr(key));
    auto known = lastLoadState.find(contentType);
    if (known != lastLoadState.end()) {
        this->applyLoadState(known->second);
    } else {
        loadingDetail->setText("tsvitch/xtream/loading/connecting"_i18n);
        loadingBar->setProgress(-1);
        loadingBar->setVisibility(brls::Visibility::VISIBLE);
    }
    loadingBox->setVisibility(brls::Visibility::VISIBLE);
}

void HomeLive::hideLoading() {
    loadingType = -1;
    loadingBox->setVisibility(brls::Visibility::GONE);
}

void HomeLive::onXtreamLoad(const tsvitch::XtreamLoadState& state) {
    // Remembered also for lists downloading in the background: opening one shows where it is
    lastLoadState[state.contentType] = state;
    if (state.phase == tsvitch::XtreamLoadState::PREPARING && state.bytes > 0) {
        XtreamStore::rememberDownloadSize(state.contentType, state.bytes);
        sizeEstimates[state.contentType] = state.bytes;
    }
    if (state.contentType == loadingType) this->applyLoadState(state);
}

std::string HomeLive::downloadText(int contentType, const tsvitch::XtreamLoadState& state, float& fraction) {
    double received = state.bytes / 1048576.0;
    int64_t total   = state.total;
    bool estimated  = false;
    if (total <= 0) {
        auto known = sizeEstimates.find(contentType);
        if (known == sizeEstimates.end())
            known = sizeEstimates.emplace(contentType, XtreamStore::lastDownloadSize(contentType)).first;
        total     = known->second;
        estimated = true;
    }
    // Nothing tells the size (first download from a server that does not say it), or the list grew
    if (total <= 0 || (estimated && state.bytes > total)) {
        fraction = -1;
        return fmt::format("{:.1f} MB", received);
    }
    fraction = std::min(estimated ? 0.99f : 1.0f, static_cast<float>(state.bytes) / static_cast<float>(total));
    return fmt::format(estimated ? "{:.1f} / ~{:.1f} MB" : "{:.1f} / {:.1f} MB", received, total / 1048576.0);
}

void HomeLive::applyLoadState(const tsvitch::XtreamLoadState& state) {
    // The bar: the part downloaded when the size is known (or estimated), otherwise a sliding segment
    bool bar       = true;
    float fraction = -1;
    switch (state.phase) {
        case tsvitch::XtreamLoadState::QUEUED:
            loadingDetail->setText("tsvitch/xtream/loading/queued"_i18n);
            bar = false;
            break;
        case tsvitch::XtreamLoadState::CATEGORIES:
            loadingDetail->setText("tsvitch/xtream/loading/categories"_i18n);
            break;
        case tsvitch::XtreamLoadState::DOWNLOADING:
            if (state.bytes <= 0)
                loadingDetail->setText("tsvitch/xtream/loading/connecting"_i18n);
            else
                loadingDetail->setText(brls::getStr("tsvitch/xtream/loading/downloading",
                                                    this->downloadText(state.contentType, state, fraction)));
            break;
        case tsvitch::XtreamLoadState::RETRY:
            loadingDetail->setText(
                brls::getStr("tsvitch/xtream/loading/retry", state.retryInSeconds, state.attempt, state.attempts));
            bar = false;
            break;
        case tsvitch::XtreamLoadState::PREPARING:
            loadingDetail->setText("tsvitch/xtream/loading/preparing"_i18n);
            fraction = 1;
            break;
    }
    loadingBar->setProgress(fraction);
    loadingBar->setVisibility(bar ? brls::Visibility::VISIBLE : brls::Visibility::GONE);
}

void HomeLive::registerBackAction() {
    this->registerAction("hints/back"_i18n, brls::BUTTON_B, [this](...) {
        if (isSearchActive)
            this->cancelSearch();
        else
            brls::Application::giveFocus(this->getTabBar());
        return true;
    });
}

void HomeLive::schedulePrefetch() {
    auto isValid = validityFlag;
    brls::delay(3000, [this, isValid]() {
        if (!isValid->load() || !hasSource) return;
        // The provider gets one request at a time: the list the user waits for goes first
        if (foregroundFetches.empty())
            this->prefetchMissingLists();
        else
            this->schedulePrefetch();
    });
}

void HomeLive::prefetchMissingLists() {
    if (prefetchStarted || !isXtreamMode) return;
    prefetchStarted = true;
    // Movie and series lists saved by an older version are downloaded again once: the discovery screen needs
    // their TMDB ids (not when lists refresh only by hand)
    bool autoRefresh = ProgramConfig::instance().getSettingItem(SettingItem::XTREAM_AUTO_REFRESH, 0) != 2;
    // Small lists first; the server gets one request at a time anyway
    for (int type : {0, 2, 1}) {
        bool missing = !contentCache.count(type) && !XtreamStore::exists(type);
        bool upgrade = autoRefresh && XtreamStore::needsUpgrade(type);
        if (!missing && !upgrade) continue;
        brls::Logger::info("HomeLive: downloading list type {} in the background ({})", type,
                           missing ? "never saved" : "older format");
        this->fetchXtreamContent(type, 0, true);
    }
}

void HomeLive::updateActionLabels() {
    if (!isXtreamMode) return;
    // Whole phrases per type ("Search movies" / "Film ara"): word order differs between languages
    const char* type = currentLoadType == 2 ? "series" : currentLoadType == 1 ? "movies" : "live";
    if (searchAllBox->getChecked()) type = "all";
    searchLabel->setText(brls::getStr(std::string("tsvitch/xtream/search_label/") + type));
}

void HomeLive::refreshCurrent() {
    brls::Logger::info("HomeLive: refresh requested (type={})", currentLoadType);
    if (globalSearch) this->enterContentType(currentLoadType);
    isSearchActive      = false;
    focusGridOnNextList = true;

    this->leaveLists();
    if (isXtreamMode) {
        contentCache.erase(currentLoadType);
        this->loadXtreamContent(currentLoadType, true);
        return;
    }

    recyclingGrid->showSkeleton();
    this->showGroups(false);
    channelsList.clear();
    ChannelManager::get()->remove();
    this->requestLiveList();
}

void HomeLive::onError(const std::string& error) {
    brls::Logger::error("Fragment HomeLive: onError: {}", error);
    auto isValid = validityFlag;
    brls::sync([this, error, isValid]() {
        if (!isValid->load()) return;
        // Said in the place of the list, with the focus on the button that tries again
        this->recyclingGrid->setError(brls::getStr("tsvitch/home/load_error", error));
        this->showGroups(false);
        if (this->holdsFocus()) brls::Application::giveFocus(refreshButton);
    });
}

std::vector<std::string> HomeLive::buildGroupTitles() {
    // Categories in the order of the list (the server's order in Xtream)
    std::vector<std::string> titles;
    std::unordered_set<std::string> seen;
    hasAddedDates = false;
    for (const auto& item : this->channelsList) {
        if (seen.insert(groupOf(item)).second) titles.push_back(groupOf(item));
        if (item.added > 0) hasAddedDates = true;
    }
    // M3U8 keeps its alphabetical order
    if (!isXtreamMode) std::sort(titles.begin(), titles.end());

    // The PIN check is done once per category, not once per item
    hiddenGroups.clear();
    for (const auto& title : titles) {
        if (ProgramConfig::instance().isCategoryLocked(title) && !unlockedCategories.count(title))
            hiddenGroups.insert(title);
    }

    if (isXtreamMode) {
        ProgramConfig::instance().addKnownCategories(titles);
        if (titles.size() > 1) {
            std::vector<std::string> virtualGroups;
            if (currentLoadType != 0 && hasAddedDates) virtualGroups.push_back(recentGroupLabel());
            virtualGroups.push_back(allGroupLabel());
            // Movies and series: their genres as tiles (Action, Comedy...)
            if (currentLoadType != 0) virtualGroups.push_back(genresGroupLabel());
            titles.insert(titles.begin(), virtualGroups.begin(), virtualGroups.end());
        }
    }
    return titles;
}

tsvitch::LiveM3u8ListResult HomeLive::itemsForGroup(const std::string& group) const {
    tsvitch::LiveM3u8ListResult out;
    if (this->isGenresGroup(group)) return out;
    bool virtualGroups = isXtreamMode;
    if (virtualGroups && group == allGroupLabel()) {
        out.reserve(channelsList.size());
        for (const auto& item : channelsList)
            if (!hiddenGroups.count(groupOf(item))) out.push_back(item);
    } else if (virtualGroups && group == recentGroupLabel()) {
        std::vector<const tsvitch::LiveM3u8*> recent;
        for (const auto& item : channelsList)
            if (item.added > 0 && !hiddenGroups.count(groupOf(item))) recent.push_back(&item);
        size_t count = std::min(RECENT_LIMIT, recent.size());
        std::partial_sort(recent.begin(), recent.begin() + count, recent.end(),
                          [](const tsvitch::LiveM3u8* a, const tsvitch::LiveM3u8* b) { return a->added > b->added; });
        out.reserve(count);
        for (size_t i = 0; i < count; i++) out.push_back(*recent[i]);
    } else {
        for (const auto& item : channelsList)
            if (groupOf(item) == group) out.push_back(item);
    }
    this->sortItems(out);
    return out;
}

void HomeLive::sortItems(tsvitch::LiveM3u8ListResult& items) const {
    if (!isXtreamMode || currentLoadType == 0 || sortMode == 0) return;
    auto by = [&items](auto better) { std::stable_sort(items.begin(), items.end(), better); };
    switch (sortMode) {
        case 1:
            by([](const tsvitch::LiveM3u8& a, const tsvitch::LiveM3u8& b) { return a.added > b.added; });
            break;
        case 2:
            by([](const tsvitch::LiveM3u8& a, const tsvitch::LiveM3u8& b) { return a.rating > b.rating; });
            break;
        case 3: {
            // A-Z with Turkish letters folded: every title is folded once, not on each comparison
            std::vector<std::pair<std::string, size_t>> keys;
            keys.reserve(items.size());
            for (size_t i = 0; i < items.size(); i++) keys.emplace_back(tsvitch::foldForSearch(items[i].title), i);
            std::stable_sort(keys.begin(), keys.end(),
                             [](const auto& a, const auto& b) { return a.first < b.first; });
            tsvitch::LiveM3u8ListResult sorted;
            sorted.reserve(items.size());
            for (const auto& key : keys) sorted.push_back(std::move(items[key.second]));
            items.swap(sorted);
            break;
        }
        case 4:
            by([](const tsvitch::LiveM3u8& a, const tsvitch::LiveM3u8& b) { return a.year > b.year; });
            break;
        default:
            break;
    }
}

static const char* SORT_KEYS[] = {"tsvitch/xtream/sort/server", "tsvitch/xtream/sort/recent",
                                  "tsvitch/xtream/sort/rating", "tsvitch/xtream/sort/name",
                                  "tsvitch/xtream/sort/year"};

void HomeLive::updateSortLabel() {
    int mode = sortMode >= 0 && sortMode < 5 ? sortMode : 0;
    sortLabel->setText(brls::getStr("tsvitch/xtream/sort/label", brls::getStr(SORT_KEYS[mode])));
}

void HomeLive::pickSort() {
    std::vector<std::string> names;
    for (const char* key : SORT_KEYS) names.push_back(brls::getStr(key));
    auto isValid = validityFlag;
    BaseDropdown::text(
        "tsvitch/xtream/sort/title"_i18n, names,
        [this, isValid](int mode) {
            if (!isValid->load() || mode < 0 || mode == sortMode) return;
            sortMode = mode;
            ProgramConfig::instance().setSettingItem(SettingItem::XTREAM_SORT_MODE, mode);
            this->updateSortLabel();
            this->refreshVisibleItems();
        },
        sortMode);
}

void HomeLive::refreshVisibleItems() {
    if (globalSearch) {
        this->showSearchResults(currentLoadType);
        return;
    }
    if (channelsList.empty()) return;
    if (isSearchActive && !lastSearch.empty()) {
        this->filter(lastSearch);
        return;
    }
    int index = ProgramConfig::instance().getSettingItem(SettingItem::GROUP_SELECTED_INDEX, 0);
    if (index >= 0 && index < (int)currentGroups.size()) this->selectGroupContent(currentGroups[index]);
}

void HomeLive::applyGridLayout() {
    bool posters                      = isXtreamMode && currentLoadType != 0;
    recyclingGrid->spanCount          = posters ? 5 : 4;
    recyclingGrid->estimatedRowHeight = posters ? 305 : 200;

    // ZL opens the sort menu where sorting exists
    if (posters && sortActionId < 0) {
        sortActionId = this->registerAction("tsvitch/xtream/sort/title"_i18n, brls::BUTTON_LT, [this](...) {
            this->pickSort();
            return true;
        });
    } else if (!posters && sortActionId >= 0) {
        // No sort for this list: ZL does nothing and has no hint. Replaced by button, not removed by id: borealis
        // gives replaced actions the same id, so removing by id could take away the Back button.
        this->registerAction("", brls::BUTTON_LT, [](brls::View*) { return true; }, true);
        sortActionId = -1;
    }
}

brls::View* HomeLive::getDefaultFocus() {
    if (!hasSource) return setupButton;
    if (auto* view = recyclingGrid->getDefaultFocus()) return view;
    if (auto* view = upRecyclingGrid->getDefaultFocus()) return view;
    return this->headerFocus();
}

brls::View* HomeLive::headerFocus() {
    CustomButton* chips[] = {typeLive, typeMovies, typeSeries};
    return isXtreamMode ? chips[currentLoadType] : (CustomButton*)refreshButton;
}

bool HomeLive::holdsFocus() {
    for (brls::View* view = brls::Application::getCurrentFocus(); view; view = view->getParent())
        if (view == this || view == this->getTabBar()) return true;
    return false;
}

void HomeLive::leaveLists() {
    for (brls::View* view = brls::Application::getCurrentFocus(); view; view = view->getParent()) {
        if (view != (brls::View*)recyclingGrid && view != (brls::View*)upRecyclingGrid) continue;
        brls::Application::giveFocus(this->headerFocus());
        return;
    }
}

void HomeLive::focusContent() {
    if (this->holdsFocus()) brls::Application::giveFocus(this->getDefaultFocus());
}

void HomeLive::registerListActions() {
    this->registerBackAction();

    this->registerAction("hints/search"_i18n, brls::BUTTON_Y, [this](...) {
        this->search();
        return true;
    });

    this->registerAction("hints/toggle_favorite"_i18n, brls::BUTTON_X, [this](...) {
        this->toggleFavorite();
        return true;
    });

    // Live channels cannot be downloaded: the button only explains that, so it gets no hint there
    this->registerAction(
        "tsvitch/download/action"_i18n, brls::BUTTON_RT,
        [this](...) {
            this->downloadVideo();
            return true;
        },
        isXtreamMode && currentLoadType == 0);
}

void HomeLive::onLiveList(tsvitch::LiveM3u8ListResult result, bool firstLoad) {
    brls::Logger::info("Fragment HomeLive: onLiveList - received {} channels", result.size());
    this->hideLoading();
    if (result.empty()) {
        recyclingGrid->setEmpty();
        this->showGroups(false);
        return;
    }

    isSearchActive = false;
    this->registerListActions();

    this->channelsList = std::move(result);

    // Guarda em cache (em memória) para não refazer o fetch ao voltar (só no Xtream)
    if (isXtreamMode) contentCache[currentLoadType] = this->channelsList;

    auto isValidFlag = validityFlag;
    brls::sync([this, isValidFlag, firstLoad]() {
        if (!isValidFlag->load() || this->channelsList.empty()) return;

        auto groupTitles    = this->buildGroupTitles();
        this->currentGroups = groupTitles;
        this->applyGridLayout();

        int lastIndex = ProgramConfig::instance().getSettingItem(SettingItem::GROUP_SELECTED_INDEX, 0);
        if (lastIndex < 0 || lastIndex >= (int)groupTitles.size()) lastIndex = 0;
        // Não abrir automaticamente uma categoria bloqueada: escolhe a primeira liberada
        if (hiddenGroups.count(groupTitles[lastIndex])) {
            for (size_t i = 0; i < groupTitles.size(); ++i) {
                if (!hiddenGroups.count(groupTitles[i])) {
                    lastIndex = (int)i;
                    break;
                }
            }
        }
        const std::string selectedGroup = groupTitles[lastIndex];
        selectedGroupIndex              = lastIndex;
        ProgramConfig::instance().setSettingItem(SettingItem::GROUP_SELECTED_INDEX, lastIndex);

        auto filtered = hiddenGroups.count(selectedGroup) ? tsvitch::LiveM3u8ListResult{}
                                                          : this->itemsForGroup(selectedGroup);
        brls::Logger::info("HomeLive: {} groups, selected '{}' with {} items", groupTitles.size(), selectedGroup,
                           filtered.size());

        if (this->isGenresGroup(selectedGroup))
            this->showGenreTiles();
        else if (filtered.empty())
            recyclingGrid->setEmpty();
        else
            recyclingGrid->setDataSource(
                new DataSourceLiveVideoList(std::move(filtered), this->isVirtualGroup(selectedGroup)));

        if (groupTitles.size() > 1) {
            this->showGroups(true);
            auto* upList = new DataSourceUpList(groupTitles, [this](const std::string& group) {
                this->selectGroupContent(group);
            });
            upList->markSelected(lastIndex);
            upRecyclingGrid->setDataSource(upList);
            upRecyclingGrid->selectRowAt(lastIndex, false);
        } else {
            this->showGroups(false);
        }

        if (focusGridOnNextList) {
            focusGridOnNextList = false;
            this->focusContent();
        }

        // M3U8: salva in background con timestamp (non blocca UI)
        if (firstLoad && !isXtreamMode) {
            brls::Logger::info("HomeLive: First load detected, will save {} channels with timestamp (async)",
                               this->channelsList.size());
            auto toSave = this->channelsList;
            brls::Threading::async([data = std::move(toSave)]() {
                try {
                    ChannelManager::get()->saveWithTimestamp(data);
                    brls::Logger::info("HomeLive: Async saveWithTimestamp completed successfully");
                } catch (const std::exception& e) {
                    brls::Logger::error("HomeLive: Exception in async saveWithTimestamp: {}", e.what());
                } catch (...) {
                    brls::Logger::error("HomeLive: Unknown exception in async saveWithTimestamp");
                }
            });
        }
    });
}

void HomeLive::selectGroupIndex(size_t index) {
    auto* datasource = dynamic_cast<DataSourceUpList*>(upRecyclingGrid->getDataSource());
    if (!datasource) return;
    if (index >= datasource->getItemCount()) return;
    this->selectedGroupIndex = index;
    // setSelectedIndex dispara onGroupSelected -> selectGroupContent (que aplica o bloqueio)
    datasource->setSelectedIndex(upRecyclingGrid, index);
    upRecyclingGrid->selectRowAt(index, false);

    brls::Logger::debug("selectGroupIndex: {}", index);
}

void HomeLive::selectGroupContent(const std::string& group) {
    // Bloqueio parental: categoria travada e não liberada nesta sessão pede o PIN
    if (hiddenGroups.count(group)) {
        recyclingGrid->setEmpty();
        this->promptCategoryPin(group, [this, group]() {
            unlockedCategories.insert(group);
            hiddenGroups.erase(group);
            this->selectGroupContent(group);
        });
        return;
    }

    if (this->isGenresGroup(group)) {
        this->showGenreTiles();
        return;
    }
    waitingGenres = false;
    // The genre tiles changed the grid's columns
    this->applyGridLayout();
    auto filtered = this->itemsForGroup(group);
    if (filtered.empty())
        recyclingGrid->setEmpty();
    else
        recyclingGrid->setDataSource(new DataSourceLiveVideoList(std::move(filtered), this->isVirtualGroup(group)));
}

bool HomeLive::isVirtualGroup(const std::string& group) const {
    return isXtreamMode && (group == allGroupLabel() || group == recentGroupLabel());
}

bool HomeLive::isGenresGroup(const std::string& group) const {
    return isXtreamMode && currentLoadType != 0 && group == genresGroupLabel();
}

void HomeLive::showGenreTiles() {
    auto& catalog = Catalog::instance();
    if (!catalog.isLoaded()) {
        // The catalogue's changed event shows them
        waitingGenres = true;
        catalog.ensureLoaded();
        recyclingGrid->showSkeleton();
        return;
    }
    waitingGenres = false;
    // The movies' genres come from TMDB: the fetch may have waited for the catalogue
    tsvitch::TmdbService::instance().refresh();
    auto tiles                        = tsvitch::discover::genreTiles(currentLoadType);
    recyclingGrid->spanCount          = 4;
    recyclingGrid->estimatedRowHeight = 118;
    if (tiles.empty()) {
        bool tmdb = tsvitch::TmdbService::instance().enabled();
        recyclingGrid->setEmpty(currentLoadType == 1 && !tmdb ? "tsvitch/discover/genres_need_tmdb"_i18n
                                                              : "tsvitch/discover/genres_wait"_i18n);
        return;
    }
    recyclingGrid->setDataSource(new DataSourceGenreTiles(std::move(tiles)));
}

void HomeLive::promptCategoryPin(const std::string& category, std::function<void()> onUnlock) {
    brls::Application::getImeManager()->openForText(
        [this, category, onUnlock](const std::string& text) {
            if (text == ProgramConfig::instance().getParentalPin()) {
                onUnlock();
            } else {
                brls::Application::notify("tsvitch/parental/wrong_pin"_i18n);
            }
        },
        "tsvitch/parental/enter_pin"_i18n, "", 8, "", 0);
}

void HomeLive::toggleFavorite() {
    //get focus item
    auto* item = dynamic_cast<RecyclingGridItemLiveVideoCard*>(this->recyclingGrid->getFocusedItem());
    if (!item) return;

    //get channel
    tsvitch::LiveM3u8 channel = item->getChannel();

    FavoriteManager::get()->toggle(channel);

    if (FavoriteManager::get()->isFavorite(channel)) {
        item->setFavoriteIcon(true);
    } else {
        item->setFavoriteIcon(false);
    }
}

void HomeLive::search() {
    bool all = isXtreamMode && searchAllBox->getChecked();
    if (this->channelsList.empty() && !all) return;
    // The dialog says what is searched: channels, movies, series or everything
    const char* title = all                    ? "tsvitch/xtream/search_label/all"
                        : currentLoadType == 2 ? "tsvitch/xtream/search_label/series"
                        : currentLoadType == 1 ? "tsvitch/xtream/search_label/movies"
                                               : "tsvitch/xtream/search_label/live";
    brls::Application::getImeManager()->openForText([this](const std::string& text) { this->filter(text); },
                                                    brls::getStr(title), "", 32, "", 0);
}

void HomeLive::cancelSearch() {
    if (globalSearch) {
        this->enterContentType(currentLoadType);
        return;
    }
    isSearchActive = false;
    if (currentGroups.empty()) return;
    int index = ProgramConfig::instance().getSettingItem(SettingItem::GROUP_SELECTED_INDEX, 0);
    if (index < 0 || index >= (int)currentGroups.size()) index = 0;
    this->showGroups(currentGroups.size() > 1);
    this->selectGroupContent(currentGroups[index]);
    this->focusContent();
}

/// The items with the text in their title
static void findItems(const tsvitch::LiveM3u8ListResult& list, const std::string& needle,
                      tsvitch::LiveM3u8ListResult& found) {
    for (const auto& item : list)
        if (tsvitch::foldForSearch(item.title).find(needle) != std::string::npos) found.push_back(item);
}

void HomeLive::searchEverywhere(const std::string& needle) {
    if (!currentGroups.empty())
        lastGroup[currentLoadType] = ProgramConfig::instance().getSettingItem(SettingItem::GROUP_SELECTED_INDEX, 0);
    currentGroups.clear();
    globalSearch = true;
    globalResults.clear();
    // A list on its way is kept for later and does not cover the results
    xtreamLoadSerial++;
    waitingGenres = false;
    this->hideLoading();
    this->leaveLists();
    this->showGroups(false);
    recyclingGrid->showSkeleton();
    this->updateChips();

    // The lists in memory here, the others from the SD card off the UI thread.
    // ponytail: a list that was never downloaded gives no results (they are all fetched after the first start)
    auto results = std::make_shared<std::map<int, tsvitch::LiveM3u8ListResult>>();
    std::vector<int> onCard;
    for (int type = 0; type <= 2; type++) {
        auto cached = contentCache.find(type);
        if (cached != contentCache.end())
            findItems(cached->second, needle, (*results)[type]);
        else
            onCard.push_back(type);
    }
    int serial   = ++searchSerial;
    auto isValid = validityFlag;
    cpr::async([this, isValid, serial, needle, results, onCard]() {
        for (int type : onCard) {
            tsvitch::LiveM3u8ListResult list;
            int64_t savedAt = 0;
            auto& found     = (*results)[type];
            if (XtreamStore::load(type, list, savedAt)) findItems(list, needle, found);
        }
        brls::sync([this, isValid, serial, results]() {
            if (!isValid->load() || serial != searchSerial) return;
            // Categories locked by the PIN stay hidden in the results too
            std::unordered_map<std::string, bool> locked;
            int first    = -1;
            for (auto& [type, items] : *results) {
                items.erase(std::remove_if(items.begin(), items.end(),
                                           [this, &locked](const tsvitch::LiveM3u8& item) {
                                               auto [it, isNew] = locked.try_emplace(groupOf(item), false);
                                               if (isNew)
                                                   it->second = ProgramConfig::instance().isCategoryLocked(it->first) &&
                                                                !unlockedCategories.count(it->first);
                                               return it->second;
                                           }),
                            items.end());
                if (first < 0 && !items.empty()) first = type;
            }
            globalResults = std::move(*results);
            // What is shown stays when it has results, otherwise the first list that has some
            bool stay = first < 0 || !globalResults[currentLoadType].empty();
            this->showSearchResults(stay ? currentLoadType : first);
        });
    });
}

void HomeLive::showSearchResults(int contentType) {
    currentLoadType = contentType;
    this->updateActionLabels();
    this->updateChips();
    this->registerListActions();
    // Still looking: the results show when they are all there
    if (globalResults.empty()) return;

    auto items = globalResults[contentType];
    this->sortItems(items);
    if (items.empty()) this->leaveLists();
    this->applyGridLayout();
    this->showGroups(false,
                     items.empty() ? "" : brls::getStr("tsvitch/xtream/search_results", items.size(), lastSearch));
    if (items.empty())
        recyclingGrid->setEmpty(brls::getStr("tsvitch/xtream/no_results", lastSearch));
    else
        recyclingGrid->setDataSource(new DataSourceLiveVideoList(std::move(items)));
    this->focusContent();
}

void HomeLive::filter(const std::string& key) {
    // Case and Turkish letters do not matter: "ates" finds "Ateş"
    std::string needle = tsvitch::foldForSearch(key);
    needle.erase(0, needle.find_first_not_of(' '));
    needle.erase(needle.find_last_not_of(' ') + 1);
    if (needle.empty()) return;

    isSearchActive = true;
    lastSearch     = key;
    if (isXtreamMode && searchAllBox->getChecked()) {
        this->searchEverywhere(needle);
        return;
    }
    tsvitch::LiveM3u8ListResult found;
    findItems(this->channelsList, needle, found);
    // Categories locked by the PIN stay hidden in the results too
    found.erase(std::remove_if(found.begin(), found.end(),
                               [this](const tsvitch::LiveM3u8& item) { return hiddenGroups.count(groupOf(item)) > 0; }),
                found.end());

    this->sortItems(found);
    this->showGroups(false, found.empty() ? "" : brls::getStr("tsvitch/xtream/search_results", found.size(), key));
    // The results are posters even when the genre tiles were shown
    waitingGenres = false;
    if (found.empty()) this->leaveLists();
    this->applyGridLayout();
    if (found.empty())
        recyclingGrid->setEmpty(brls::getStr("tsvitch/xtream/no_results", key));
    else
        recyclingGrid->setDataSource(new DataSourceLiveVideoList(std::move(found)));
    this->focusContent();
}

void HomeLive::onShow() {
    brls::Logger::info("Fragment HomeLive: onShow called");

    // Again here: the side menu gives the screen its own Back action after it was created
    this->registerBackAction();
    if (!hasSource) return;

    // Xtream lists are cached in memory and on the SD card: nothing to reload when coming back
    // (the old check looked at the M3U8 cache and downloaded the whole list again)
    if (isXtreamMode) return;

    // Se il caricamento iniziale è ancora in corso, non fare nulla
    if (isInitialLoadInProgress) {
        brls::Logger::debug("HomeLive onShow: Initial load still in progress, skipping");
        return;
    }
    
    // Smart refresh: controlla se abbiamo già canali in memoria
    if (!channelsList.empty()) {
        brls::Logger::debug("HomeLive onShow: Already have {} channels in memory, checking if refresh needed", channelsList.size());
        
        // Per decidere se ricaricare, controlla l'età della cache
        int iptvMode = ProgramConfig::instance().getSettingItem(SettingItem::IPTV_MODE, 0);
        int maxCacheAge = (iptvMode == 1) ? 5 : 15; // Xtream: 5 min, M3U8: 15 min
        
        brls::Threading::async([this, maxCacheAge, iptvMode, validityFlag = this->validityFlag] {
            // Controlla se l'app è ancora valida prima di procedere
            if (!validityFlag || !validityFlag->load()) {
                brls::Logger::debug("HomeLive onShow: async task canceled - app exiting");
                return;
            }
            
            bool needsRefresh = !ChannelManager::get()->isCacheValid(maxCacheAge);
            
            brls::sync([this, needsRefresh, iptvMode, validityFlag]() {
                // Controlla di nuovo la validità prima di aggiornare l'UI
                if (!validityFlag || !validityFlag->load()) {
                    brls::Logger::debug("HomeLive onShow: sync task canceled - app exiting");
                    return;
                }
                
                if (needsRefresh) {
                    brls::Logger::info("HomeLive onShow: Cache expired, refreshing channels (IPTV mode: {})", iptvMode);
                    this->requestLiveList();
                } else {
                    brls::Logger::debug("HomeLive onShow: Cache still valid, no refresh needed");
                    // Solo ricarica i dati delle grid per aggiornare la UI
                    this->recyclingGrid->reloadData();
                    this->upRecyclingGrid->reloadData();
                }
            });
        });
        return;
    }
    
    // Se non abbiamo canali e il caricamento iniziale non è in corso, usa lo stesso meccanismo del costruttore
    brls::Logger::debug("HomeLive onShow: No channels in memory and no initial load in progress, loading...");
    
    int iptvMode = ProgramConfig::instance().getSettingItem(SettingItem::IPTV_MODE, 0);
    brls::Threading::async([this, iptvMode, validityFlag = this->validityFlag] {
        // Controlla se l'app è ancora valida prima di procedere
        if (!validityFlag || !validityFlag->load()) {
            brls::Logger::debug("HomeLive onShow: fallback async task canceled - app exiting");
            return;
        }
        
        auto cachedChannels = ChannelManager::get()->loadIfValid();
        
        brls::sync([this, cachedChannels, validityFlag]() {
            // Controlla di nuovo la validità prima di aggiornare l'UI
            if (!validityFlag || !validityFlag->load()) {
                brls::Logger::debug("HomeLive onShow: fallback sync task canceled - app exiting");
                return;
            }
            
            if (!cachedChannels.empty()) {
                brls::Logger::info("HomeLive onShow: Using valid cached channels ({} channels)", cachedChannels.size());
                this->onLiveList(cachedChannels, false);
            } else {
                brls::Logger::info("HomeLive onShow: No valid cache, requesting fresh channels");
                this->requestLiveList();
            }
        });
    });
    
    brls::Logger::debug("HomeLive onShow: onShow completed");
}

void HomeLive::onCreate() {
    brls::Logger::debug("Fragment HomeLive: onCreate called");

    // Non fare niente qui - il caricamento è già gestito nel costruttore
    // in modo completamente asincrono per evitare blocchi dell'UI
    brls::Logger::debug("HomeLive onCreate: Delegating to constructor for async loading");
}

HomeLive::~HomeLive() { 
    brls::Logger::debug("Fragment HomeLiveActivity: delete");
    if (loadObserverOwner == this) {
        CLIENT::setXtreamLoadObserver(nullptr);
        loadObserverOwner = nullptr;
    }
    
    // Cancella la sottoscrizione all'evento di uscita solo se è stata creata
    if (hasExitSubscription) {
        brls::Application::getExitEvent()->unsubscribe(exitEventSubscription);
    }
    
    // Invalidate the flag to prevent callbacks from accessing this object
    if (validityFlag) {
        validityFlag->store(false);
    }
    Catalog::instance().getChangedEvent()->unsubscribe(catalogSubscription);
}

brls::View* HomeLive::create() { 
    brls::Logger::debug("HomeLive::create() called - creating new HomeLive instance");
    return new HomeLive(); 
}

void HomeLive::downloadVideo() {
    // Ottieni l'item attualmente focalizzato
    auto* item = dynamic_cast<RecyclingGridItemLiveVideoCard*>(this->recyclingGrid->getFocusedItem());
    if (!item) {
        brls::Logger::warning("HomeLive::downloadVideo: No focused item");
        return;
    }
    tsvitch::startVideoDownload(item->getChannel());
}