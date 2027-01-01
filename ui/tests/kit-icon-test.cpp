// A Pocket Native game's own icon on the 3DS shelf: its launcher names it, the kit's folder has the picture. In both
// places the launchers can be, behind the art the player has, and in front of it with Game pictures on Game icon. And on
// the Wii shelf, whose launchers are in roms/wii.
#include "library.h"
#include "theme.h"
#include "../rnds/RndsRaster.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <unistd.h>

namespace banana { std::string themedIcon(const std::string&, const std::string& def) { return def; } }
namespace rnds { Bitmap romIcon(const std::string&) { return Bitmap(); } }
extern "C" int stbi_write_png(char const*, int, int, int, const void*, int) { return 0; }
namespace fs = std::filesystem;

static int fails = 0;
static void check(bool ok, const std::string& what)
{
	if (!ok) { fprintf(stderr, "FAIL %s\n", what.c_str()); fails++; }
}
static void writeFile(const std::string& path, const std::string& content)
{
	fs::create_directories(fs::path(path).parent_path());
	std::ofstream(path) << content;
}
// the launcher as the kit writes it
static std::string launcher(const std::string& id)
{
	return "#!/bin/bash\nd=\"$(dirname \"$0\")\"; [ -f \"$d/engine/run\" ] || d=\"$d/Pocket Native\"\nexec bash \"$d/engine/run\" " + id + "\n";
}

int main()
{
	std::string root = "/tmp/kit-icon-test-" + std::to_string((long)getpid());
	std::string roms = root + "/roms", dir = roms + "/3ds", kit = dir + "/Pocket Native";
	fs::create_directories(root + "/data");
	writeFile(root + "/systems.conf", "[3ds]\nname = Nintendo 3DS\nfolder = 3ds\next = sh\n[wii]\nname = Nintendo Wii\next = sh\n");
	auto icon = [&](const std::string& id) { return kit + "/games/" + id + "/icon.png"; };
	writeFile(kit + "/engine/run", "");
	const std::string A = "0004000000000A00", B = "0004000000000B00", C = "0004000000000C00", D = "0004000000000D00", W = "0001000041414145";
	for (auto& id : { A, B, D, W }) writeFile(icon(id), "icon");
	writeFile(roms + "/wii/Wii Game.sh", launcher(W));
	writeFile(kit + "/Beside.sh", launcher(A));
	writeFile(dir + "/Up.sh", launcher(B));
	writeFile(kit + "/Older.sh", launcher(C));				// (no picture in its folder)
	writeFile(kit + "/Scraped.sh", launcher(D));
	writeFile(dir + "/media/box/Scraped.png", "box");
	writeFile(dir + "/media/marquee/Scraped.png", "logo");
	writeFile(kit + "/Download Play.sh", launcher("download-play"));
	writeFile(kit + "/Astray.sh", launcher("../../../../data"));
	writeFile(dir + "/Other.sh", "#!/bin/sh\nexec other-engine\n");
	setenv("BANANA_RUN", (root + "/run").c_str(), 1);
	banana::Library lib(root + "/systems.conf", roms, root + "/data", root + "/assets");
	lib.scan();
	int at = -1;
	for (int i = 0; i < lib.systemCount(); i++) if (lib.shelf(i).def.id == "3ds") at = i;
	check(at >= 0, "no 3DS shelf");
	if (at >= 0)
	{
		lib.openLibrary(at);
		auto game = [&](const std::string& name) -> rnds::GameInfo
		{
			auto& games = lib.shelf(at).games;
			for (size_t i = 0; i < games.size(); i++)
				if (fs::path(games[i].path).stem() == name) return lib.game((int)i);
			check(false, name + " isn't on the shelf");
			return rnds::GameInfo();
		};
		auto shows = [&](const std::string& name, const std::string& want)
		{
			rnds::GameInfo g = game(name);
			check(g.box == want && g.marquee == want, name + ": box \"" + g.box + "\", marquee \"" + g.marquee + "\", want \"" + want + "\"");
		};
		shows("Beside", icon(A));
		shows("Up", icon(B));
		for (const char* n : { "Older", "Download Play", "Astray", "Other" }) shows(n, "");
		// the player's box art stays, on both screens; Game icon puts the icon on the bottom one
		const std::string box = dir + "/media/box/Scraped.png";
		rnds::GameInfo g = game("Scraped");
		check(g.box == box && g.bottomBox.empty() && !g.bottomPicked, "Scraped: its box art isn't what both screens show");
		lib.dsCartIcons = true;
		g = game("Scraped");
		check(g.box == box && g.bottomBox == icon(D) && g.bottomPicked, "Scraped, Game icon: box \"" + g.box + "\", bottom \"" + g.bottomBox + "\"");
		g = game("Older");
		check(g.bottomBox.empty() && !g.bottomPicked, "Older, Game icon: a picture where there is none");
	}
	for (int i = 0; i < lib.systemCount(); i++)
		if (lib.shelf(i).def.id == "wii")
		{
			lib.openLibrary(i);
			at = -1;
			const std::string box = lib.game(0).box;
			check(lib.shelf(i).games.size() == 1 && fs::exists(box) && fs::equivalent(box, icon(W)), "Wii Game: box \"" + box + "\"");
		}
	check(at == -1, "no Wii shelf");
	fs::remove_all(root);
	if (!fails) fprintf(stderr, "kit-icon-test: all passed\n");
	return fails ? 1 : 0;
}
