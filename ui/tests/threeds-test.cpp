#include "library.h"
#include "cci_icon.h"
#include "theme.h"
#include "../rnds/RndsRaster.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <unistd.h>

namespace banana { std::string themedIcon(const std::string&, const std::string& def) { return def; } }
namespace rnds { Bitmap romIcon(const std::string&) { return Bitmap(); } }
extern "C" int stbi_write_png(char const* path, int, int, int, const void*, int)
{
	std::ofstream out(path, std::ios::binary);
	out.put('x');
	return out.good();
}
namespace fs = std::filesystem;

static void writeFile(const std::string& path, const std::string& content)
{
	fs::create_directories(fs::path(path).parent_path());
	std::ofstream(path) << content;
}

static void put32(std::string& s, size_t at, uint32_t v)
{
	for (int i = 0; i < 4; i++) s[at + i] = char(v >> (8 * i));
}

static std::string cciFixture()
{
	std::string s(0x3e00, '\0');
	s.replace(0x100, 4, "NCSD");
	put32(s, 0x120, 1); put32(s, 0x124, 0x1e);
	s.replace(0x300, 4, "NCCH");
	s[0x38f] = 4;
	put32(s, 0x3a0, 1); put32(s, 0x3a4, 0x1d);
	s.replace(0x410, 4, "icon");
	put32(s, 0x41c, 0x36c0);
	s.replace(0x600, 4, "SMDH");
	const size_t p = 0x600 + 0x24c0;
	s[p] = '\0'; s[p + 1] = char(0xf8);			// (0,0), red
	s[p + 2] = char(0xe0); s[p + 3] = 7;			// (1,0), green
	s[p + 4] = 31;									// (0,1), blue
	s[p + 128] = char(0xff); s[p + 129] = char(0xff);	// (8,0), white
	s[p + 768] = char(0xff); s[p + 769] = char(0xff);	// (0,8), white
	return s;
}

// The Nintendo 3DS shelf holds two kinds of entry in roms/3ds: Pocket Native's kit launchers (<game>.sh beside
// its "Pocket Native" folder) and Peel 3DS ROM files. Each file is its own entry with its own metadata and art,
// the ROMs the kit keeps inside its folder are not entries, and a card's play counts and favourites (keyed
// 3ds/<rel>, as before this shelf took ROMs) still belong to the entries they were recorded for.
int main(int argc, char** argv)
{
	std::string root = std::string(argc > 1 ? argv[1] : "/tmp") + "/threeds-test-" + std::to_string((long)getpid());
	std::string roms = root + "/roms", data = root + "/data", dir = roms + "/3ds";
	fs::create_directories(data);
	writeFile(root + "/systems.conf",
		"[3ds]\nname = Nintendo 3DS\nmaker = Nintendo\nfolder = 3ds\n"
		"ext = sh 3ds cci cxi 3dsx zcci\n"
		"run = /usr/libexec/banana/run-3ds %ROM%\n"
		"pick = /usr/libexec/banana/run-3ds-pick %ROM%\n"
		"perf = performance\n");
	// Pocket Native's kit folder as its PC kit makes it: launchers at its top level, the ROM each game was
	// rebuilt from in roms/ inside it (and the old pocket-native/ layout beside them)
	writeFile(dir + "/Pocket Native/Game.sh", "#!/bin/sh\n");
	writeFile(dir + "/Pocket Native/roms/0004000000030800.3ds", "kit rom");
	writeFile(dir + "/Pocket Native/games/0004000000030800/title.so", "");
	writeFile(dir + "/Pocket Native/games/0004000000030800/game.3ds", "kit rom");
	writeFile(dir + "/Pocket Native/engine/run", "#!/bin/sh\n");
	writeFile(dir + "/pocket-native/games/0004000000055D00/game.3ds", "old kit rom");
	// Peel ROM files in the folder itself and in a folder of the player's own
	const std::string cci = cciFixture();
	writeFile(dir + "/Rom Game.3ds", cci);
	writeFile(dir + "/Homebrew.3dsX", "rom");
	writeFile(dir + "/sub/Deep.cci", cci);
	writeFile(dir + "/Broken.cci", "rom");
	writeFile(dir + "/Install.cia", "installer, not a game Peel can start");
	// the same stem as a launcher and as a ROM file: two entries, told apart by their own file
	writeFile(dir + "/Duel.sh", "#!/bin/sh\n");
	writeFile(dir + "/Duel.3dsx", "rom");
	writeFile(dir + "/media/box/pocket-duel.png", "pocket cover");
	writeFile(dir + "/media/box/peel-duel.png", "peel cover");
	writeFile(dir + "/media/box/deep.png", "deep cover");
	writeFile(dir + "/gamelist.xml",
		"<?xml version=\"1.0\"?>\n<gameList>\n"
		"<game><path>./Duel.sh</path><name>Pocket Duel</name><image>./media/box/pocket-duel.png</image></game>\n"
		"<game><path>./Duel.3dsx</path><name>Peel Duel</name><image>./media/box/peel-duel.png</image></game>\n"
		"<game><path>./Rom Game.3ds</path><name>Rom Game</name><developer>Maker</developer></game>\n"
		"<game><path>./sub/Deep.cci</path><image>./media/box/deep.png</image></game>\n"
		"</gameList>\n");
	// what a card already has: this game's plays and star, recorded under its 3ds/<rel> key
	writeFile(data + "/playstats.tsv", "3ds/Rom Game.3ds\t4\t3600\t1700000000\n3ds/Pocket Native/Game.sh\t2\t60\t1600000000\n");
	writeFile(data + "/favorites.txt", "3ds/Rom Game.3ds\n");
	setenv("BANANA_RUN", (root + "/run").c_str(), 1);
	banana::Library lib(root + "/systems.conf", roms, data, root + "/assets");
	lib.scan();
	int fails = 0;
	auto check = [&fails](bool ok, const std::string& what)
	{
		if (!ok) { fprintf(stderr, "FAIL %s\n", what.c_str()); ++fails; }
	};
	auto icon = banana::cciIcon(dir + "/Rom Game.3ds");
	auto pixel = [&](int x, int y, int r, int g, int b)
	{
		const size_t at = (y * 48 + x) * 4;
		return icon.px.size() == 48 * 48 * 4 && icon.px[at] == r && icon.px[at + 1] == g &&
			icon.px[at + 2] == b && icon.px[at + 3] == 255;
	};
	check(icon.w == 48 && icon.h == 48 && pixel(0, 0, 255, 0, 0) && pixel(1, 0, 0, 255, 0) &&
		pixel(0, 1, 0, 0, 255) && pixel(8, 0, 255, 255, 255) && pixel(0, 8, 255, 255, 255),
		"CCI icon colors and tile order");
	check(!banana::cciIcon(dir + "/sub/Deep.cci").empty(), ".cci image supplies an icon");
	writeFile(root + "/trimmed.cci", cci.substr(0, 0x3cc0));
	check(!banana::cciIcon(root + "/trimmed.cci").empty(), "trimmed CCI keeps its icon");
	auto rejected = [&](const std::string& contents, const char* message)
	{
		const std::string path = root + "/bad.cci";
		writeFile(path, contents);
		check(banana::cciIcon(path).empty(), message);
	};
	std::string bad = cci;
	bad[0x38f] = 0;
	rejected(bad, "encrypted NCCH falls back");
	bad = cci; bad.replace(0x600, 4, "bad!");
	rejected(bad, "invalid SMDH falls back");
	bad = cci; put32(bad, 0x418, 0xffffffff);
	rejected(bad, "icon outside ExeFS falls back");
	rejected(cci.substr(0, 0x3000), "truncated CCI falls back");
	const banana::Shelf* shelf = nullptr;
	for (int i = 0; i < lib.systemCount(); ++i)
		if (lib.shelf(i).def.id == "3ds") shelf = &lib.shelf(i);
	check(shelf != nullptr, "the 3ds shelf is on the row");
	if (!shelf) { fs::remove_all(root); return 1; }
	check(shelf->def.run == "/usr/libexec/banana/run-3ds %ROM%", "a launcher's run line is run-3ds, as before");
	check(shelf->def.pick == "/usr/libexec/banana/run-3ds-pick %ROM%", "the pick naming Peel's run line for ROM files");
	std::set<std::string> rels;
	const banana::Game *pocket = nullptr, *peel = nullptr, *rom = nullptr;
	for (const auto& g : shelf->games)
	{
		rels.insert(g.rel);
		if (g.rel == "Duel.sh") pocket = &g;
		if (g.rel == "Duel.3dsx") peel = &g;
		if (g.rel == "Rom Game.3ds") rom = &g;
	}
	const std::set<std::string> want = { "Broken.cci", "Duel.3dsx", "Duel.sh", "Homebrew.3dsX", "Pocket Native/Game.sh", "Rom Game.3ds", "sub/Deep.cci" };
	if (rels != want)
	{
		std::string got;
		for (const auto& r : rels) got += (got.empty() ? "" : ", ") + r;
		fprintf(stderr, "FAIL shelf entries: got [%s]\n", got.c_str());
		++fails;
	}
	check(pocket && pocket->title == "Pocket Duel" && pocket->box == dir + "/media/box/pocket-duel.png",
		"the .sh entry keeps its own gamelist name and cover");
	check(peel && peel->title == "Peel Duel" && peel->box == dir + "/media/box/peel-duel.png",
		"the ROM entry of the same stem keeps its own gamelist name and cover");
	check(rom && rom->developer == "Maker" && rom->plays == 4 && rom->seconds == 3600 && rom->fav,
		"a ROM file's metadata, plays and star under its 3ds/<rel> key");
	int row = -1;
	for (int i = 0; i < lib.systemCount(); ++i)
		if (lib.shelf(i).def.id == "3ds") row = i;
	if (row >= 0)
	{
		check(!lib.system(row).resumeLabel.empty(), "last played 3DS game uses its icon");
		lib.openLibrary(row);
		for (int i = 0; i < lib.gameCount(); i++)
		{
			if (lib.gameAt(i).rel == "Rom Game.3ds")
				check(!lib.game(i).box.empty(), "3DS game without art uses its cached icon");
			if (lib.gameAt(i).rel == "sub/Deep.cci")
				check(lib.game(i).box == dir + "/media/box/deep.png", "existing CCI box art takes precedence");
			if (lib.gameAt(i).rel == "Broken.cci")
				check(lib.game(i).box.empty(), "invalid CCI falls back to system art");
		}
	}
	fs::remove_all(root);
	if (!fails) fprintf(stderr, "threeds-test: all passed\n");
	return fails ? 1 : 0;
}
