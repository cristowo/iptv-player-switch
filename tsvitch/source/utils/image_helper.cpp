#include <borealis/core/singleton.hpp>
#include <borealis/core/application.hpp>
#include <borealis/core/cache_helper.hpp>
#include <borealis/core/thread.hpp>
#include <stb_image.h>

#include "utils/image_helper.hpp"
#include "api/tsvitch/util/http.hpp"
#include "api/tsvitch/util/md5.hpp"
#include "utils/atomic_file.hpp"
#include "utils/config_helper.hpp"
#include "utils/picture.hpp"

#ifdef USE_WEBP
#include <webp/decode.h>
#endif

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <vector>

/// Set when the app closes: pictures still loading stop at once
static std::atomic<bool> stopping{false};

void ImageHelper::stopRequests() { stopping = true; }

class ImageThreadPool : public cpr::ThreadPool, public brls::Singleton<ImageThreadPool> {
public:
    ImageThreadPool() : cpr::ThreadPool(1, ImageHelper::REQUEST_THREADS, std::chrono::milliseconds(5000)) {
        brls::Logger::info("max_thread_num: {}", this->max_thread_num);
        this->Start();
    }

    ~ImageThreadPool() override { this->Stop(); }
};

ImageHelper::ImageHelper(brls::Image* view) : imageView(view) {}

ImageHelper::~ImageHelper() { brls::Logger::verbose("delete ImageHelper {}", (size_t)this); }

std::shared_ptr<ImageHelper> ImageHelper::with(brls::Image* view) {
    std::lock_guard<std::mutex> lock(requestMutex);
    std::shared_ptr<ImageHelper> item;

    // A picture this view still waits for must not replace the new one when it arrives
    auto previous = requestMap.find(view);
    if (previous != requestMap.end() && (*previous->second)->imageView == view) (*previous->second)->cancel();

    if (!requestPool.empty() && (*requestPool.begin())->getImageView() == nullptr) {
        item = *requestPool.begin();
        item->setImageView(view);
        requestPool.splice(requestPool.end(), requestPool, requestPool.begin());
    } else {
        item = std::make_shared<ImageHelper>(view);
        requestPool.emplace_back(item);
    }

    auto iter         = --requestPool.end();
    requestMap[view]  = iter;
    item->currentIter = iter;

    item->isCancel = false;

    item->imageView->ptrLock();

    item->imageView->setFreeTexture(false);

    brls::Logger::verbose("with view: {} {} {}", (size_t)view, (size_t)item.get(), (size_t)(*iter).get());

    return item;
}

void ImageHelper::load(std::string url, int maxSide) {
    this->imageUrl = url;
    this->maxSide  = maxSide;
    // The same picture may be on a card and, bigger, on its information screen
    this->cacheKey = maxSide > 0 ? url + "#" + std::to_string(maxSide) : url;

    int tex = brls::TextureCache::instance().getCache(this->cacheKey);
    if (tex > 0) {
        this->imageView->innerSetImage(tex);
        this->clean();
        return;
    }

    ImageThreadPool::instance().Submit([this]() {
        if (this->isCancel) {
            this->clean();
            return;
        }
        this->requestImage();
    });
}

namespace {

constexpr size_t MAX_FILE_SIZE = 192 * 1024;  // bigger originals are not worth the space
constexpr size_t KEY_SIZE      = 32;          // the md5 of the url, at the start of each file

std::filesystem::path cacheDir() {
    return std::filesystem::path(ProgramConfig::instance().getConfigDir()) / "cache" / "pictures";
}

/// 4096 places (16 folders of 256 files), chosen by the md5 of the url: a new picture replaces the one that had its
/// place. The cache can never grow past that and needs no index and no cleaning; usually 100 MB or less.
std::filesystem::path cacheFile(const std::string& key) { return cacheDir() / key.substr(0, 1) / key.substr(1, 2); }

/// Connections to the picture servers: one is taken for a picture and given back, still open, for the next one.
/// Not thread_local: the Switch does not construct those objects, and the first picture closed the app.
/// Never destroyed: a picture may still be loading while the app closes.
struct Sessions {
    std::mutex mutex;
    std::vector<std::unique_ptr<cpr::Session>> free;

    static Sessions& instance() {
        static auto* sessions = new Sessions();
        return *sessions;
    }

    std::unique_ptr<cpr::Session> take() {
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (!free.empty()) {
                auto session = std::move(free.back());
                free.pop_back();
                return session;
            }
        }
        return std::make_unique<cpr::Session>();
    }

    void give(std::unique_ptr<cpr::Session> session) {
        std::lock_guard<std::mutex> lock(mutex);
        free.push_back(std::move(session));
    }
};

}  // namespace

void ImageHelper::setSaveOnCard(bool save) {
    saveOnCard = save;
    if (save) return;
    brls::async([]() {
        std::error_code ec;
        std::filesystem::remove_all(cacheDir(), ec);
    });
}

std::string ImageHelper::fetch() {
    std::string key = websocketpp::md5::md5_hash_hex(this->imageUrl);
    auto file       = cacheFile(key);
    if (saveOnCard) {
        if (std::ifstream in{file, std::ios::binary | std::ios::ate}; in) {
            auto size = static_cast<size_t>(std::max<std::streamoff>(in.tellg(), 0));
            std::string owner(KEY_SIZE, '\0');
            in.seekg(0);
            if (size > KEY_SIZE && in.read(&owner[0], KEY_SIZE) && owner == key) {
                std::string data(size - KEY_SIZE, '\0');
                if (in.read(&data[0], static_cast<std::streamsize>(data.size()))) return data;
            }
        }
    }

    auto session = Sessions::instance().take();
    session->SetVerifySsl(tsvitch::HTTP::VERIFY);
    session->SetProxies(tsvitch::HTTP::PROXIES);
    session->SetUrl(cpr::Url{this->imageUrl});
    session->SetTimeout(cpr::Timeout{20000});
    session->SetConnectTimeout(cpr::ConnectTimeout{10000});
    session->SetProgressCallback(cpr::ProgressCallback([this](...) -> bool { return !this->isCancel && !stopping; }));
    cpr::Response r = session->Get();
    Sessions::instance().give(std::move(session));
    if (r.status_code != 200 || r.text.empty()) return "";
    if (saveOnCard && r.text.size() <= MAX_FILE_SIZE) {
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(), ec);
        // Two cards may ask for the same logo at once
        static std::mutex writing;
        std::lock_guard<std::mutex> lock(writing);
        tsvitch::writeFileAtomic(file, key + r.text);
    }
    return std::move(r.text);
}

void ImageHelper::requestImage() {
    std::string data = this->fetch();
    if (data.empty() || this->isCancel) {
        this->clean();
        return;
    }

    auto bytes = reinterpret_cast<const uint8_t*>(data.data());
    int width = 0, height = 0;
    auto picture = std::make_shared<tsvitch::Picture>();
#ifdef USE_WEBP
    // By content, not by name: many servers send webp under .jpg or without extension
    if (data.size() > 12 && data.compare(0, 4, "RIFF") == 0 && data.compare(8, 4, "WEBP") == 0) {
        uint8_t* pixels = WebPDecodeRGBA(bytes, data.size(), &width, &height);
        *picture        = tsvitch::preparePicture(pixels, width, height, this->maxSide);
        WebPFree(pixels);
    } else
#endif
    {
        int channels    = 0;
        uint8_t* pixels = stbi_load_from_memory(bytes, static_cast<int>(data.size()), &width, &height, &channels, 4);
        *picture        = tsvitch::preparePicture(pixels, width, height, this->maxSide);
        stbi_image_free(pixels);
    }
    if (picture->pixels.empty()) {
        // Not a picture (an error page, or a damaged file): ask the server again next time
        std::error_code ec;
        std::filesystem::remove(cacheFile(websocketpp::md5::md5_hash_hex(this->imageUrl)), ec);
        this->clean();
        return;
    }

    brls::sync([this, picture]() {
        auto& cache = brls::TextureCache::instance();
        int tex     = cache.getCache(this->cacheKey);
        if (tex <= 0) {
            tex = nvgCreateImageRGBA(brls::Application::getNVGContext(), picture->width, picture->height, 0,
                                     picture->pixels.data());
            if (tex > 0) cache.addCache(this->cacheKey, tex);
        }
        if (tex > 0) {
            // A view that was cleared or given another picture in the meantime keeps what it shows now;
            // the cache keeps this one for a later view and may drop it when full
            if (this->isCancel)
                cache.removeCache(tex);
            else
                this->imageView->innerSetImage(tex);
        }
        this->clean();
    });
}

void ImageHelper::clean() {
    std::lock_guard<std::mutex> lock(requestMutex);

    if (this->imageView) this->imageView->ptrUnlock();

    requestPool.splice(requestPool.begin(), requestPool, this->currentIter);
    this->imageView   = nullptr;
    this->currentIter = requestPool.end();
}

void ImageHelper::clear(brls::Image* view) {
    brls::TextureCache::instance().removeCache(view->getTexture());
    view->clear();

    std::lock_guard<std::mutex> lock(requestMutex);

    if (requestMap.find(view) == requestMap.end()) return;

    brls::Logger::verbose("clear view: {} {}", (size_t)view, (size_t)(*requestMap[view]).get());

    if ((*requestMap[view])->imageView == view) {
        (*requestMap[view])->cancel();
    }
    requestMap.erase(view);
}

void ImageHelper::cancel() {
    brls::Logger::verbose("Cancel request: {}", this->imageUrl);
    this->isCancel = true;
}

// TMDB serves every poster in several sizes: a card only needs a small one, which loads and decodes
// much faster than the 600x900 originals most Xtream servers link to
std::string ImageHelper::smallPoster(const std::string& url) {
    static const std::string tmdb = "image.tmdb.org/t/p/";
    auto start                    = url.find(tmdb);
    if (start == std::string::npos) return url;
    start += tmdb.size();
    auto end = url.find('/', start);
    if (end == std::string::npos) return url;
    return url.substr(0, start) + "w185" + url.substr(end);
}

void ImageHelper::setRequestThreads(size_t num) {
    REQUEST_THREADS                            = num;
    ImageThreadPool::instance().min_thread_num = 1;
    ImageThreadPool::instance().max_thread_num = num;
}

void ImageHelper::setImageView(brls::Image* view) { this->imageView = view; }

brls::Image* ImageHelper::getImageView() { return this->imageView; }
