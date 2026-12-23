// g++ -std=c++17 -Itsvitch/include tests/files_and_pictures_test.cpp -o t && ./t
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <iterator>

#include "utils/atomic_file.hpp"
#include "utils/picture.hpp"

namespace fs = std::filesystem;

static std::string read(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), {}};
}

int main() {
    auto file = fs::temp_directory_path() / "iptv_atomic_test.json";
    auto temp = fs::path(file) += ".tmp";
    fs::remove(file);
    fs::remove(temp);
    assert(tsvitch::writeFileAtomic(file, "one") && read(file) == "one");
    assert(tsvitch::writeFileAtomic(file, "two") && read(file) == "two" && !fs::exists(temp));
    fs::rename(file, temp);  // power cut between removing the old file and the rename
    tsvitch::recoverFile(file);
    assert(read(file) == "two" && !fs::exists(temp));
    std::ofstream(temp) << "ha";  // power cut while writing: the old file wins
    tsvitch::recoverFile(file);
    assert(read(file) == "two");
    fs::remove(file);
    fs::remove(temp);
    assert(!tsvitch::writeFileAtomic("/no/such/folder/x", "a"));

    // 4x2: the left half opaque red, the right half transparent with green hidden in it
    std::vector<uint8_t> source;
    for (int i = 0; i < 8; i++) {
        bool left = i % 4 < 2;
        for (int v : {left ? 200 : 0, left ? 0 : 255, 0, left ? 255 : 0}) source.push_back(static_cast<uint8_t>(v));
    }
    auto same = tsvitch::preparePicture(source.data(), 4, 2, 0);
    assert(same.width == 6 && same.height == 4 && same.pixels.size() == 96);
    assert(same.pixels[0] == 0 && same.pixels[3] == 0);                            // the border is transparent
    assert(same.pixels[(6 + 1) * 4] == 200 && same.pixels[(6 + 1) * 4 + 3] == 255);  // the first pixel
    auto half = tsvitch::preparePicture(source.data(), 4, 2, 2);
    assert(half.width == 4 && half.height == 3);
    assert(half.pixels[(4 + 1) * 4] == 200 && half.pixels[(4 + 1) * 4 + 3] == 255);
    assert(half.pixels[(4 + 2) * 4 + 1] == 0 && half.pixels[(4 + 2) * 4 + 3] == 0);  // no green halo
    auto one = tsvitch::preparePicture(source.data(), 4, 2, 1);  // half red, half nothing
    assert(one.width == 3 && one.pixels[(3 + 1) * 4] == 200 && one.pixels[(3 + 1) * 4 + 3] == 127);
    std::vector<uint8_t> thin(1000 * 4, 255);
    assert(tsvitch::preparePicture(thin.data(), 1000, 1, 360).height == 3);  // never 0 high
    assert(tsvitch::preparePicture(nullptr, 0, 0, 360).pixels.empty());
    std::puts("ok");
}
