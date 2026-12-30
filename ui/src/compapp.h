#pragma once
// banana-ui: companion apps - a companion that is a program of its own, installed from the Store and updated on its own,
// in place of the built-in ones for the games it knows. The contract with such an app is docs/COMPANION-APPS.md.
//
// An app's folder (/data/store/apps/<id>) has a companion.conf: its name, the systems it is for, the program. Before a
// game of those systems starts the program is asked whether it takes it (--takes <system> <rom>); if so it runs beside
// the game. It reads the game's memory through the companion export (bcomp.h: it is the consumer) and paints its pages
// into the companion overlay (bovl.h: it is the painter). Who shows the picture:
//   - a game with the game panel (GBA...): banana-ui, on the panel (Panel below, the overlay's presenter);
//   - a DS game: BananaDS, over the game's bottom screen, as with the built-in DS companion.
// An emulator that doesn't attach to the export but answers READ_CORE_MEMORY (RetroArch) is read for it by Relay.
#include "bcomp.h"
#include "bovl.h"
#include "panelpages.h"
#include "../rnds/RndsUI.h"
#include <functional>
#include <memory>
#include <string>
#include <sys/types.h>
#include <utility>
#include <vector>

namespace banana::compapp
{
	constexpr int API = 1;	// the contract's version: companion.conf's api, BANANA_COMPANION_API in the app's environment

	struct Def { std::string id, name, dir, exe; std::vector<std::string> systems; };
	// the apps' folder: the Store's, or $BANANA_COMPANION_APPS (tests)
	std::string appsDir();
	// a folder's companion.conf: false when it has none, or one this BananaOS can't use (*why, when it is there)
	bool readDef(const std::string& dir, Def& out, std::string* why = nullptr);
	// the installed apps, by folder name
	std::vector<Def> installed(const std::string& root = appsDir());
	// whether the app takes the game (its program asked; no answer in time: no)
	bool takes(const Def& d, const std::string& system, const std::string& rom, int timeoutMs = 1500);
	// the first installed app for the system that takes the game
	bool find(const std::string& system, const std::string& rom, Def& out, const std::string& root = appsDir());

	// the overlay's file for an app's game: made before the app starts, removed after the game
	class OverlayFile
	{
	public:
		~OverlayFile() { close(); }
		bool create(int w, int h, const std::string& path = BOVL_DEFAULT_PATH);
		void close();
		bovl_shm* raw() const { return shm; }
		const std::string& file() const { return path; }
		bool painting() const { return shm && bovl_painting(shm); }
	private:
		bovl_shm* shm = nullptr;
		std::string path;
	};

	// the app's process while its game runs
	class App
	{
	public:
		~App() { stop(); }
		typedef std::vector<std::pair<std::string, std::string>> Env;
		// starts it and waits till it paints (it opened the overlay: the emulator may start). False: it couldn't, ended, or
		// said nothing in time (stopped again)
		bool start(const Def& d, const Env& env, const OverlayFile& ov, const std::string& log, int timeoutMs = 2000);
		bool running();		// false once it ended (or was never started)
		// asked to end (SIGTERM: it keeps what it has to), made to after graceMs
		void stop(int graceMs = 2000);
		pid_t pid() const { return child; }
	private:
		pid_t child = -1;
	};

	// RetroArch read for the app: the app's requests in the export as READ_CORE_MEMORY lines for RetroArch's stdin, the
	// replies from its stdout back into the export. The app sees an attached emulator, whichever runs. It attaches only
	// once RetroArch answered with data and nobody else has: BananaFront attaches by itself, and answers those lines too
	class Relay
	{
	public:
		~Relay() { close(); }
		void open(const std::string& path) { close(); file = path; }
		void close();
		std::string requests(const bcomp_shm* s, double nowMs);	// the lines to write now ("" none)
		void feed(const char* data, size_t n);
		bool attached() const { return prod.shm != nullptr; }
	private:
		std::string file, part;
		bcomp_producer prod{};
		bool other = false;			// an emulator attached itself: nothing to do
		bool probed = false;		// RetroArch answered the probe
		double probeAt = -1e9, sentAt = 0;
		uint32_t seq = 0;			// the request being answered
		std::vector<bcomp_range> want;
		std::vector<uint32_t> status;
		std::vector<uint8_t> data;
		size_t at = 0;				// the next of want to be answered
		size_t dataAt = 0;
		void line(const std::string& l);
		void yield();
	};

	// the app's picture on the game panel: the overlay's presenter. Its pages show from the start; until the first
	// picture is there (or for an app that ended) the panel is its menu
	class Panel : public PanelPages
	{
	public:
		~Panel() { close(); }
		bool open(rnds::Backend* be, int screen, int w, int h, const std::string& path);
		void close();
		void ended() { dead = true; }	// (the app is gone: the menu, no icon)
		bool active() const override { return shm && !dead; }
		bool pagesShown() const override { return active() && wantOpen && have; }
		bool update(double nowMs) override;
		void draw() override;
		void touch(bool down, int x, int y, double nowMs) override;
		void touchMove(int x, int y, double nowMs) override;
		void showMenu() override { setOpen(false); }
		void toggle(double) override { setOpen(!wantOpen); }
		int badge() const override;
		std::string view() const override { return !active() ? "" : pagesShown() ? "pages:app" : "game"; }
		// how long the loop may wait before it looks again (ms): short while pictures and touches come, for they have no
		// wake-up of their own
		int wait(double nowMs) const;
		uint64_t frames = 0;			// (statistics)
	private:
		bovl_shm* shm = nullptr;
		rnds::Backend* be = nullptr;
		int screen = 1, W = 0, H = 0;
		bool wantOpen = false, have = false, dead = false;
		uint64_t frame = 0;				// the frame pic holds
		double busyAt = -1e9;
		std::vector<uint16_t> pic;		// the picture (RGB565, W x H)
		// the picture as textures, a cell each: a new texture only for the cells that changed (a texture never changes, and
		// the backend draws again only where another one is)
		static constexpr int CELL = 128;
		int cols = 0, rows = 0;
		std::vector<rnds::TexPtr> cells;
		std::vector<uint8_t> stale;
		mutable std::unique_ptr<bovl_icon> icon;	// (for its badge)
		mutable uint32_t iconSeq = 0;
		void setOpen(bool on);
		void push(uint32_t type, int x, int y, double nowMs);
	};
}
