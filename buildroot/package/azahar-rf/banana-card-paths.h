#pragma once

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>
#include <fcntl.h>
#include <linux/fs.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace BananaCardPaths {

namespace fs = std::filesystem;

inline std::string SaveRoot() {
    const char* data = std::getenv("BANANA_AZAHAR_DATA");
    return data && *data ? std::string(data) + "/saves/3ds/" : "";
}

inline bool Move(const fs::path& source, const fs::path& destination, std::string& error) {
    std::error_code ec;
    fs::create_directories(destination.parent_path(), ec);
    if (!ec) {
        if (syscall(SYS_renameat2, AT_FDCWD, source.c_str(), AT_FDCWD, destination.c_str(),
                    RENAME_NOREPLACE) != 0) {
            ec = std::error_code(errno, std::generic_category());
        }
    }
    if (ec) {
        error = "cannot move " + source.string() + " to " + destination.string() + ": " +
                (ec == std::errc::file_exists ? "already exists; both were kept" : ec.message());
        return false;
    }
    return true;
}

inline bool List(const fs::path& path, std::vector<fs::path>& entries, std::string& error) {
    std::error_code ec;
    fs::directory_iterator it(path, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        entries.push_back(it->path());
    }
    if (ec) {
        error = "cannot read " + path.string() + ": " + ec.message();
        return false;
    }
    return true;
}

inline bool Migrate(const fs::path& sdmc, const fs::path& saves, std::string& error) {
    const fs::path card = sdmc / "Nintendo 3DS" / "00000000000000000000000000000000" /
                          "00000000000000000000000000000000";
    std::error_code ec;
    const auto exists = [&](const fs::path& path) {
        const bool found = fs::exists(path, ec);
        if (ec) {
            error = "cannot inspect " + path.string() + ": " + ec.message();
        }
        return found;
    };
    const fs::path titles = card / "title";
    if (exists(titles)) {
        std::vector<fs::path> highs;
        if (!List(titles, highs, error)) return false;
        for (const auto& high : highs) {
            if (!fs::is_directory(high, ec)) {
                if (ec) break;
                continue;
            }
            std::vector<fs::path> lows;
            if (!List(high, lows, error)) return false;
            for (const auto& low : lows) {
                if (!fs::is_directory(low, ec)) {
                    if (ec) break;
                    continue;
                }
                const fs::path source = low / "data";
                if (exists(source) &&
                    !Move(source, saves / "title" / high.filename() / low.filename() / "data", error)) {
                    return false;
                }
                if (ec) break;
            }
            if (ec) break;
        }
        if (ec) {
            error = "cannot read " + titles.string() + ": " + ec.message();
            return false;
        }
    } else if (ec) {
        return false;
    }
    const fs::path extdata = card / "extdata";
    if (exists(extdata)) {
        std::vector<fs::path> highs;
        if (!List(extdata, highs, error)) return false;
        for (const auto& high : highs) {
            const fs::path target = saves / "extdata" / high.filename();
            if (!fs::exists(target, ec)) {
                if (ec) break;
                if (!Move(high, target, error)) return false;
            } else if (fs::is_directory(high, ec) && fs::is_directory(target, ec)) {
                std::vector<fs::path> lows;
                if (!List(high, lows, error)) return false;
                for (const auto& low : lows) {
                    if (!Move(low, target / low.filename(), error)) return false;
                }
            } else {
                if (ec) break;
                error = "cannot move " + high.string() + ": " + target.string() +
                        " already exists; both were kept";
                return false;
            }
        }
        if (ec) {
            error = "cannot read " + extdata.string() + ": " + ec.message();
            return false;
        }
    } else if (ec) {
        return false;
    }
    return true;
}

inline bool TranslateArchive(std::string& path, const std::string& sd_prefix) {
    static constexpr std::string_view card =
        "Nintendo 3DS/00000000000000000000000000000000/00000000000000000000000000000000/";
    const std::string prefix = sd_prefix + std::string(card);
    if (path.compare(0, prefix.size(), prefix) != 0) return false;
    const std::string rest = path.substr(prefix.size());
    if (rest.compare(0, 8, "extdata/") == 0) {
        path = SaveRoot() + rest;
        return true;
    }
    if (rest.compare(0, 6, "title/") == 0) {
        const auto high_end = rest.find('/', 6);
        const auto low_end = high_end == std::string::npos ? high_end : rest.find('/', high_end + 1);
        if (low_end != std::string::npos &&
            (rest.compare(low_end, 5, "/data") == 0) &&
            (rest.size() == low_end + 5 || rest[low_end + 5] == '/')) {
            path = SaveRoot() + rest;
            return true;
        }
    }
    return false;
}

} // namespace BananaCardPaths
