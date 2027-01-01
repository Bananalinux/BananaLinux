#!/usr/bin/env python3
import subprocess
import tempfile
from pathlib import Path

patch = Path("buildroot/package/azahar-rf/0014-banana-card-paths.patch").read_text()
start = patch.index(" std::string SerializePath(const std::string& input, bool is_saving)")
end = patch.index('     StringReplace(result, "%CITRA_USER_DIR%"', start)
added = "\n".join(line[1:] for line in patch[start:end].splitlines() if line.startswith("+"))

source = r"""
#include <cassert>
#include <cstdlib>
#include <map>
#include <string>
#include "banana-card-paths.h"

enum class UserPath { UserDir, SDMCDir, NANDDir, StatesDir, ShaderDir, LogDir, ConfigDir, CacheDir };
std::map<UserPath, std::string> paths = {
    {UserPath::UserDir, "/data/azahar/"}, {UserPath::SDMCDir, "/data/azahar/sdmc/"},
    {UserPath::NANDDir, "/data/azahar/nand/"}, {UserPath::StatesDir, "/data/states/3ds/"},
    {UserPath::ShaderDir, "/data/azahar/cache/shaders/"}, {UserPath::LogDir, "/data/banana/logs/azahar/"},
    {UserPath::ConfigDir, "/data/azahar/config/"}, {UserPath::CacheDir, "/data/azahar/cache/xdg/"},
};
const auto default_paths = paths;
const std::string& GetUserPath(UserPath path) { return paths.at(path); }
const std::string& GetDefaultUserPath(UserPath path) { return default_paths.at(path); }
std::string SanitizePath(std::string path) {
    while (path.size() > 1 && path.back() == '/') path.pop_back();
    return path;
}
void StringReplace(std::string& path, const std::string& key, const std::string& value, bool saving) {
    const auto& from = saving ? value : key;
    const auto& to = saving ? key : value;
    if (from.empty()) return;
    const auto pos = path.find(from);
    if (pos != std::string::npos) path.replace(pos, from.size(), to);
}
std::string SerializePath(const std::string& input, bool is_saving) {
    auto result = input;
    StringReplace(result, "%CITRA_ROM_FILE%", "/data/roms/3ds/Game.3ds", is_saving);
@ADDED@
    StringReplace(result, "%CITRA_USER_DIR%", GetUserPath(UserPath::UserDir), is_saving);
    StringReplace(result, "%CITRA_USER_SDMC%", GetUserPath(UserPath::SDMCDir), is_saving);
    StringReplace(result, "%CITRA_USER_NAND%", GetUserPath(UserPath::NANDDir), is_saving);
    return result;
}
int main() {
    setenv("BANANA_AZAHAR_DATA", "/data", 1);
    const std::string old = "/data/saves/azahar/data/azahar-emu";
    const std::string card = "Nintendo 3DS/00000000000000000000000000000000/00000000000000000000000000000000/";
    const std::string title = "title/00040000/00055d00/";
    assert(SerializePath(old + "/sdmc/" + card + title + "data/00000001/main", false)
           == "/data/saves/3ds/" + title + "data/00000001/main");
    assert(SerializePath(old + "/sdmc/" + card + title + "content/00000000.app", false)
           == "/data/azahar/sdmc/" + card + title + "content/00000000.app");
    assert(SerializePath("%CITRA_USER_SDMC%" + card + "extdata/00000000/00000001/user/", false)
           == "/data/saves/3ds/extdata/00000000/00000001/user/");
    assert(SerializePath("%CITRA_USER_DIR%sdmc/" + card + title + "data/00000001.metadata", false)
           == "/data/saves/3ds/" + title + "data/00000001.metadata");
    assert(SerializePath(old + "/sdmc/Nintendo 3DS/save", false) == "/data/azahar/sdmc/Nintendo 3DS/save");
    assert(SerializePath(old + "/nand/data/", false) == "/data/azahar/nand/data/");
    assert(SerializePath(old + "/load/foo", false) == "/data/azahar/load/foo");
    assert(SerializePath("%CITRA_USER_DIR%sdmc/Nintendo 3DS/save", false) == "/data/azahar/sdmc/Nintendo 3DS/save");
    assert(SerializePath("%CITRA_USER_DIR%sdmc", false) == "/data/azahar/sdmc");
    assert(SerializePath("%CITRA_USER_DIR%sdmc-other/file", false) == "/data/azahar/sdmc-other/file");
    assert(SerializePath("/data/saves/azahar/config/azahar-emu/custom", false) == "/data/azahar/config/custom");
    assert(SerializePath("/elsewhere/nand", false) == "/elsewhere/nand");
    auto saved = SerializePath("/data/saves/3ds/title/00040000/00055d00/data/00000001/main", true);
    assert(SerializePath(saved, false) == "/data/saves/3ds/title/00040000/00055d00/data/00000001/main");
    paths[UserPath::SDMCDir] = "/custom/sd/";
    assert(SerializePath(old + "/sdmc/custom/save", false) == "/data/azahar/sdmc/custom/save");
    assert(SerializePath("%CITRA_USER_SDMC%save", false) == "/custom/sd/save");
    assert(SerializePath("/custom/sd/" + card + title + "data/00000001/main", false)
           == "/data/saves/3ds/" + title + "data/00000001/main");
    unsetenv("BANANA_AZAHAR_DATA");
    assert(SerializePath(old + "/sdmc/save", false) == old + "/sdmc/save");
}
""".replace("@ADDED@", added)

with tempfile.TemporaryDirectory() as directory:
    binary = str(Path(directory) / "azahar-paths-test")
    subprocess.run(
        ["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-I", "buildroot/package/azahar-rf",
         "-x", "c++", "-", "-o", binary],
        input=source, text=True, check=True,
    )
    subprocess.run([binary], check=True)

    migration = r"""
#include <iostream>
#include "banana-card-paths.h"
int main(int argc, char** argv) {
    if (argc != 3) return 2;
    std::string error;
    if (!BananaCardPaths::Migrate(argv[1], argv[2], error)) {
        std::cerr << error << '\n';
        return 1;
    }
}
"""
    subprocess.run(
        ["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror", "-I", "buildroot/package/azahar-rf",
         "-x", "c++", "-", "-o", binary],
        input=migration, text=True, check=True,
    )
    root = Path(directory)
    sdmc = root / "custom-sd"
    saves = root / "saves/3ds"
    subprocess.run([binary, str(sdmc), str(saves)], check=True)
    card = sdmc / "Nintendo 3DS" / ("0" * 32) / ("0" * 32)
    title = Path("title/00040000/00055d00")
    save = card / title / "data/00000001/main"
    metadata = save.parent.parent / "00000001.metadata"
    content = card / title / "content/00000000.app"
    dlc = card / "title/0004008c/00055d00/content/00000000.app"
    extdata = card / "extdata/00000000/000000AF"
    for path in (save, metadata, content, dlc, extdata / "user/data", extdata / "metadata",
                 sdmc / "3ds/homebrew.dat"):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(path.name)
    (extdata / "boss").mkdir()
    existing = saves / title / "data/00000001/main"
    existing.parent.mkdir(parents=True)
    existing.write_text("existing")

    def run_migration(expected):
        result = subprocess.run([binary, str(sdmc), str(saves)], capture_output=True, text=True)
        assert result.returncode == expected, result.stderr
        return result.stderr

    assert "already exists" in run_migration(1)
    assert save.read_text() == "main" and existing.read_text() == "existing"
    existing.unlink()
    existing.parent.rmdir()
    existing.parent.parent.rmdir()
    run_migration(0)
    assert existing.read_text() == "main"
    assert (saves / title / "data/00000001.metadata").read_text() == "00000001.metadata"
    assert content.read_text() == "00000000.app" and dlc.read_text() == "00000000.app"
    assert (sdmc / "3ds/homebrew.dat").is_file()
    assert (saves / "extdata/00000000/000000AF/user/data").read_text() == "data"
    assert (saves / "extdata/00000000/000000AF/metadata").read_text() == "metadata"
    assert (saves / "extdata/00000000/000000AF/boss").is_dir()
    run_migration(0)
    (extdata / "user").mkdir(parents=True)
    (extdata / "user/data").write_text("other")
    assert "already exists" in run_migration(1)
    assert (extdata / "user/data").read_text() == "other"
    assert (saves / "extdata/00000000/000000AF/user/data").read_text() == "data"
    for ident in ("00000001", "00000002", "00000003"):
        path = card / "extdata/00000000" / ident / "user/data"
        path.parent.mkdir(parents=True)
        path.write_text(ident)
    (extdata / "user/data").unlink()
    (extdata / "user").rmdir()
    extdata.rmdir()
    run_migration(0)
    for ident in ("00000001", "00000002", "00000003"):
        assert (saves / "extdata/00000000" / ident / "user/data").read_text() == ident
print("azahar-paths-test: save-state paths and archive migration passed")
