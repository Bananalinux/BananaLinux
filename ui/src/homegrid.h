#pragma once
// banana-ui: the RG DDS's home menu, a paged grid of tiles on the bottom screen (apps and a folder per system) and a
// banner for the chosen one on the top screen. Drawn through rnds::Backend like the Carts menu. All positions are in
// px of the DDS's panels (720 lines), scaled by u.
// The home menu holds the systems' folders and apps, the owner's shortcuts to games and apps, and folders of those with
// names of the owner's. A shortcut is only an entry in the order file: the game stays in its system's folder.
#include "library.h"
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
		HomeGrid(Library* lib, rnds::Backend* be, const std::string& fontDir, const std::string& orderFile, float scale);
		~HomeGrid() override;
		void setHome(int sys) override;
		void setLibrary(int sys, int game) override;
		void dataChanged() override;
		View view() const override { return mView; }
		int systemIndex() const override { return mBack ? lib->currentShelf() : mSys; }
		int gameIndex() const override { return mBack ? launchedGame() : mGame; }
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
		bool takesPress() const override;
		int choice() const override { return mBoard * 100000 + (mHeld >= 0 ? 50000 : 0) + (mMenu.empty() ? 0 : 5000 * (mMenuAt + 1)) + cursor(); }
		int askedGame() const override { return mAskGame; }
		std::string takeSound() override { return std::exchange(mSound, {}); }
		std::string askedName() const override;
		void named(const std::string& name) override;

	private:
		enum Kind { FOLDER, APP, GAME, DIR, BLANK };	// (FOLDER a system's, DIR one of the owner's, BLANK an empty slot)
		enum Board { ON_HOME, ON_GAMES, ON_DIR };		// the home menu, a system's folder, a folder of the owner's
		struct Item
		{
			Kind kind = FOLDER;
			std::string id, title, eyebrow, line;	// (line: the banner's last one)
			std::string art, rom, icon;				// a picture, a DS ROM to take the icon from, the system's pixel icon
			std::string stat[3], statLabel[3];
			uint32_t tint = 0;
			bool fav = false, resume = false, made = false;
			bool apps = false;	// (the folder the apps are in)
			int shelf = -1, game = -1;	// a shortcut's: where the library has what it stands for
			std::vector<int> inside;	// a DIR's first four tiles
		};
		struct Dir { std::string id, name; std::vector<std::string> keys; std::vector<int> at; };	// (keys: Library::gameKey of what
			// is in each slot, "" nothing; at: its tile, -1 none)
		struct Row { std::string what, label; };
		struct Glide { std::string id; float x, y; };	// a tile on its way to its slot from here
		// what a finger can be on
		enum Spot { NOWHERE, TILE, BAR, SMALLER, LARGER, CLOSE, CHIP_X, CHIP_Y, CHIP_A, MARK, ROW, OUTSIDE };
		struct Hit { Spot spot = NOWHERE; int n = 0; bool operator==(const Hit& o) const { return spot == o.spot && n == o.n; } };
		struct Rect { float x, y, w, h; bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; } };
		struct Size { int cols, rows; float tile; int zoom; };	// (zoom: the pixel icons' whole-number scale)

		rnds::Source* src;
		Library* lib;				// (src, for what a shortcut needs of it)
		rnds::Backend* be;
		std::string orderFile;
		float u;					// device px per DDS px
		View mView = rnds::UI::HOME;
		Board mBoard = ON_HOME;	// what is shown (LAUNCH keeps what it started from)
		int mSys = 0, mGame = 0;
		int mSize = 1;
		// the tiles there are: the systems in the library's order, the shortcuts (in folders too), the owner's folders
		std::vector<Item> tiles, games;
		int nSys = 0;
		Item blank;
		std::vector<Dir> dirs;
		std::string mGroup;			// the group whose row this is (Library::openGroup)
		std::vector<int> home;		// each home slot's tile, -1: empty
		int homeSlot = 0, mDir = 0, dirSlot = 0;
		int folderSlot = 0;			// the home slot of the folder opened last
		std::map<std::string, int> places;	// the saved home slot of every tile ever placed
		int mBar = -1;				// the shortcut the keys are on (-1: the grid)
		int mHeld = -1;				// the tile picked up (-1: none); the cursor is where it would go
		std::string mHeldId;
		std::vector<Row> mMenu;		// the X menu's rows (empty: closed)
		int mMenuAt = 0;
		bool mBack = false;			// what was started or opened from the home menu comes back to it
		int mAskGame = -1;
		std::string mNaming;		// the folder being named ("": a new one, at mNameSlot)
		int mNameSlot = 0;
		std::vector<Glide> glides;
		std::string mSound;		// takeSound's
		bool mLifted = false, mMoved = false;	// the held tile came out of a system's folder; the finger has moved with it
		static constexpr float GY_OUT = 82;	// above it: the bar that takes a held tile out of its folder
		double glideAt = -1e9;

		double now = 0, last = 0;
		float pageF[3] = { 0, 0, 0 };	// the shown page of each board, eased
		float selX = 0, selY = 0;	// the selection's frame, eased (x counts whole pages)
		double bannerAt = -1e9, folderAt = -1e9, launchAt = -1;
		bool folderOpening = false, cued = false;
		int launchGame = -1;
		bool moving() const;
		bool mMidway = false;	// the last frame drawn was mid-movement: one more shows where it ended

		bool mDown = false, mDrag = false, mFinger = false;	// (mFinger: the held tile follows the finger)
		Hit mPress;
		float downX = 0, downY = 0, fx = 0, fy = 0, downPage = 0;
		double downAt = 0, edgeAt = -1;
		std::string mTapKey;
		std::function<void()> mQueued, mFinished;
		std::function<void(const std::string&)> mLog;

		const Size& size() const;
		int per() const { return size().cols * size().rows; }
		int cursor() const { return mBoard == ON_GAMES ? mGame : mBoard == ON_DIR ? dirSlot : homeSlot; }
		int itemAt(int slot) const;	// the tile or game in a slot of what is shown, -1: none
		int pages() const;
		Rect tileAt(int slot) const;	// on its page
		Rect cellAt(int cell) const;
		Item& gameItem(int i);
		Item& tileItem(int i);
		void fillGame(Item& it, const rnds::GameInfo& g, bool app);
		int launchedGame() const { return mView == rnds::UI::LAUNCH ? launchGame : mAskGame; }
		bool usable(int slot) const;	// the cursor can go there
		int find(const std::string& id) const;
		int slotOf(int tile) const;
		int freeFrom(int slot) const;
		int freeNear(int slot) const;
		Rect menuAt() const;
		Rect rowAt(int i) const;
		bool overFolder() const;
		bool outside() const { return mBoard == ON_DIR && fy < GY_OUT; }	// (on that bar)
		Rect heldAt() const;		// where the held tile is drawn
		const Item* chosen();
		bool inApps() const { return mBoard == ON_GAMES && mSys < nSys && tiles[mSys].apps; }
		void load();
		void sync();
		void save();
		void write(const std::string& text);
		bool writeUnsaved();
		Dir& dirOf(const std::string& id);
		Dir* holder(const std::string& id, int* slot);
		void forget(const std::string& id);
		void rebuild();
		void addOwn();
		void place();
		void select(int slot);
		void snap();
		bool step(int dx, int dy);
		bool turn(int dir);
		void resize(int to);
		bool open();
		void showGames(int game);
		void close();
		void startLaunch(int game);
		bool pickUp(bool finger);
		void takeOut();
		void letGo();
		void drop(bool keep);
		bool openMenu();
		void choose(int row);
		bool activate(const Hit& h);
		Hit hit(float x, float y) const;
		float folderP() const;
		bool motion() const { return src->topMotion(); }

		struct Job { std::string key, art, rom, icon; int box = 0, zoom = 1; bool whole = false; };
		std::mutex wm;			// one writer of the order file at a time; taken before jm
		std::mutex jm;
		std::string unsaved;		// the order file's next text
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
		void panel(const Rect& q);
		void picture(const Item& it, const Rect& r, int zoom, bool whole);
		void button(const Rect& r, bool pressed, bool lit, bool focused);
		void tile(const Item& it, Rect r, bool pressed, bool lifted);
		void grid(Board board);
		void contents(const Item& it, const Rect& r);
		void plus(const Rect& r, float s, uint32_t rgb);
		void drawTop();
		void drawBottom();
		void shutters(int screen);
		void backdrop(int screen);
	};
}
