#pragma once
// banana-ui: the RG DDS's home menu, a paged grid of tiles on the bottom screen (apps and a folder per system) and a
// banner for the chosen one on the top screen. Drawn through rnds::Backend like the Carts menu. All positions are in
// px of the DDS's panels (720 lines), scaled by u.
#include "menu.h"
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <vector>

namespace banana
{
	class HomeGrid : public Menu
	{
	public:
		// orderFile: where the tiles' places and size are kept
		HomeGrid(rnds::Source* src, rnds::Backend* be, const std::string& fontDir, const std::string& orderFile, float scale);
		void setHome(int sys) override;
		void setLibrary(int sys, int game) override;
		void dataChanged() override;
		View view() const override { return mView; }
		int systemIndex() const override { return mSys; }
		int gameIndex() const override { return mGame; }
		bool press(Button b) override;
		bool touch(int screen, float x, float y, bool down) override;
		bool touchMove(int screen, float x, float y) override;
		void touchCancel() override;
		void update(double nowMs) override;
		void render() override;
		int nextWake() const override;
		bool workOnce() override;
		void finishWork() override { while (workOnce()) {} }
		void setNotifiers(std::function<void()> queued, std::function<void()> finished) override { mQueued = queued; mFinished = finished; }
		bool animating() const override;
		void setLog(std::function<void(const std::string&)> log) override { mLog = log; }
		void timeLeftAt(float& x, float& y, float& room) const override { x = 320; y = 20; room = 240; }
		void trim() override;
		bool ownLocking() const override { return true; }	// (the jobs share only the queue, under jm)
		std::string takeTapKey() override { std::string k = mTapKey; mTapKey.clear(); return k; }
		bool takesPress() const override { return mBar >= 0 || mHeld >= 0; }

	private:
		enum Kind { FOLDER, APP, GAME };
		struct Item
		{
			Kind kind = FOLDER;
			std::string id, title, eyebrow, line;	// (line: the banner's last one)
			std::string art, rom, icon;				// a picture, a DS ROM to take the icon from, the system's pixel icon
			std::string stat[3], statLabel[3];
			uint32_t tint = 0;
			bool fav = false, resume = false, made = false;
			bool apps = false;	// (the folder the apps are in)
		};
		// what a finger can be on
		enum Spot { NOWHERE, TILE, BAR, SMALLER, LARGER, CLOSE, CHIP_X, CHIP_Y, CHIP_A, MARK };
		struct Hit { Spot spot = NOWHERE; int n = 0; bool operator==(const Hit& o) const { return spot == o.spot && n == o.n; } };
		struct Rect { float x, y, w, h; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
		struct Size { int cols, rows; float tile; int zoom; };	// (zoom: the pixel icons' whole-number scale)

		rnds::Source* src;
		rnds::Backend* be;
		std::string orderFile;
		float u;					// device px per DDS px
		View mView = rnds::UI::HOME;
		bool mFolder = false;		// a folder is open (LAUNCH keeps what it started from)
		int mSys = 0, mGame = 0;
		int mSize = 1;
		std::vector<Item> systems, games;
		std::vector<int> home;		// each home slot's system, -1: empty
		int homeSlot = 0;
		std::map<std::string, int> places;	// the saved slot of every tile ever placed
		int mBar = -1;				// the shortcut the keys are on (-1: the grid)
		int mHeld = -1;				// the slot a tile was picked up from (-1: none); homeSlot is where it would go

		double now = 0, last = 0;
		float pageF[2] = { 0, 0 };	// the shown page, eased (home, folder)
		float selX = 0, selY = 0;	// the selection's frame, eased (x counts whole pages)
		double bannerAt = -1e9, folderAt = -1e9, launchAt = -1;
		bool folderOpening = false, cued = false;
		int launchGame = -1;

		bool mDown = false, mDrag = false, mFinger = false;	// (mFinger: the held tile follows the finger)
		Hit mPress;
		float downX = 0, downY = 0, fx = 0, fy = 0, downPage = 0;
		double downAt = 0, edgeAt = -1;
		std::string mTapKey;
		std::function<void()> mQueued, mFinished;
		std::function<void(const std::string&)> mLog;

		const Size& size() const;
		int per() const { return size().cols * size().rows; }
		int cursor() const { return mFolder ? mGame : homeSlot; }
		int itemAt(int slot) const;	// the system or game in a slot of what is shown, -1: none
		int pages() const;
		Rect tileAt(int slot) const;	// on its page
		Rect cellAt(int cell) const;
		Item& gameItem(int i);
		const Item* chosen();
		bool inApps() const { return mFolder && mSys < (int)systems.size() && systems[mSys].apps; }
		void rebuild();
		void place();
		void save();
		void select(int slot);
		void snap();
		bool step(int dx, int dy);
		bool turn(int dir);
		void resize(int to);
		bool open();
		void close();
		void startLaunch(int game);
		void pickUp(bool finger);
		void drop(bool keep);
		bool activate(const Hit& h);
		Hit hit(float x, float y) const;
		float folderP() const;
		bool motion() const { return src->topMotion(); }

		struct Job { std::string key, art, rom, icon; int box = 0, zoom = 1; bool whole = false; };
		std::mutex jm;
		std::deque<Job> jobs;
		std::set<std::string> queued;
		std::vector<std::pair<std::string, rnds::TexPtr>> doneTex;
		std::map<std::string, rnds::TexPtr> arts;
		std::deque<std::string> artOrder;	// least recently wanted first
		const rnds::TexPtr* art(const Item& it, float box, int zoom, bool whole);

		std::shared_ptr<rnds::Font> fReg, fMed;
		struct TextTex { rnds::TexPtr tex; int padX = 0, padY = 0; float w = 0; };
		std::map<std::string, std::vector<TextTex>> texts;
		std::map<std::string, rnds::Sprite> boxes;
		rnds::TexPtr dots[2];
		float X(float v) const { return std::round(v * u); }
		void fill(float x, float y, float w, float h, uint32_t rgb);
		// up to maxLines lines, returns how many; align 0 left, 1 centre, 2 right; raw: a name, never translated
		int text(const std::string& t, bool medium, float size, float x, float y, uint32_t rgb, float maxW = 0, int align = 0,
			int maxLines = 1, bool raw = false, float* width = nullptr);
		void box(float x, float y, float w, float h, float radius, float border, uint32_t line, uint32_t bg, bool hollow, float shadow);
		void picture(const Item& it, const Rect& r, int zoom, bool whole);
		void button(const Rect& r, bool pressed, bool lit, bool focused);
		void tile(const Item& it, Rect r, bool pressed, bool lifted);
		void grid(bool folder);
		void drawTop();
		void drawBottom();
		void shutters(int screen);
		void backdrop(int screen);
	};
}
