#include "homegrid.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <unistd.h>

namespace banana
{
	namespace
	{
		const uint32_t INK = 0xe8e2d3, MUTED = 0x9a9488, BG = 0x17161c, SHADOW = 0x0e0d12, PLATE = 0x1d1b24, PANEL = 0x24212c,
			EMPTY = 0x2c2a35, MARK_OFF = 0x4a4653;
		const float W = 960, H = 720;						// the bottom screen, and the top one's frame
		const float GX = 24, GY = 90, GW = 912, GH = 516;	// the grid
		const float BAR_Y = 12, BAR_W = 78, BAR_H = 66, FOOT_Y = 640, FOOT_H = 62, MARK_Y = 617;
		const int BAR_N = 2;								// Settings, Search
		const double HOLD = 450, EDGE = 550, FOLDER_MS = 180, GLIDE_MS = 140, BANNER_MS = 180;
		const double SHUT_FROM = 120, SHUT_MS = 260, LAUNCH_MS = 560;

		float clamp01(double t) { return (float)std::min(1.0, std::max(0.0, t)); }
		float ease(float t) { return 1 - (1 - t) * (1 - t) * (1 - t); }
		uint32_t blend(uint32_t a, uint32_t b, float t)
		{
			auto ch = [&](int sh) { return (uint32_t)(((a >> sh) & 255) * (1 - t) + ((b >> sh) & 255) * t) << sh; };
			return ch(16) | ch(8) | ch(0);
		}
		uint32_t rgbOf(const rnds::Color& c) { return c.rgba8() >> 8; }
		uint32_t banana() { return rnds::accent.base & 0xffffff; }

		// a pixel icon without its empty margins
		rnds::Bitmap trimmed(const rnds::Bitmap& b)
		{
			int x0 = b.w, y0 = b.h, x1 = -1, y1 = -1;
			for (int y = 0; y < b.h; y++)
				for (int x = 0; x < b.w; x++)
					if (b.px[((size_t)y * b.w + x) * 4 + 3])
					{ x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
			return x1 < 0 ? b : rnds::crop(b, x0, y0, x1 - x0 + 1, y1 - y0 + 1);
		}
	}

	HomeGrid::HomeGrid(Library* lib, rnds::Backend* be, const std::string& fontDir, const std::string& orderFile, float scale)
		: src(lib), lib(lib), be(be), orderFile(orderFile), u(scale / 1.5f)
	{
		fReg = rnds::Font::load(fontDir + "/PixelifySans-Regular.ttf");
		fMed = rnds::Font::load(fontDir + "/PixelifySans-Medium.ttf");
		blank.made = true;
		blank.kind = BLANK;
		blank.eyebrow = "Empty place";
		blank.title = "New folder";
		blank.line = "Press A to make a folder here";
		blank.tint = PLATE;
		load();
		rebuild();
		homeSlot = slotOf(mSys);
	}

	HomeGrid::~HomeGrid()
	{
		writeUnsaved();
	}

	// ---- the saved places ----------------------------------------------------------------------------------------------
	// home-grid.conf, a line each:
	//   <size> size
	//   <slot> <system's id>, <slot> game:<system>/<file>, <slot> dir:<n>		a tile on the home menu
	//   0 name:dir:<n> <name>													a folder's name
	//   <slot> in:dir:<n> <system>/<file>										a game or an app in that folder
	void HomeGrid::load()
	{
		std::ifstream f(orderFile);
		if (!f) { f.clear(); f.open(orderFile + ".tmp"); }	// (the power gone between the old file and the new one)
		std::string line;
		std::set<std::string> inside;
		while (std::getline(f, line))
		{
			size_t sp = line.find(' ');
			if (sp == std::string::npos) continue;
			std::string name = line.substr(sp + 1);
			int n = atoi(line.c_str());
			if (n < 0 || n >= 1000) continue;
			const bool named = name.compare(0, 9, "name:dir:") == 0;
			if (name == "size") mSize = std::min(2, n);
			else if (named || name.compare(0, 7, "in:dir:") == 0)
			{
				const size_t from = named ? 5 : 3, end = name.find(' ');
				if (end == std::string::npos || end + 1 >= name.size()) continue;
				Dir& d = dirOf(name.substr(from, end - from));
				const std::string rest = name.substr(end + 1);
				if (named) { d.name = rest; continue; }
				if (!inside.insert(rest).second) continue;
				if (n >= (int)d.keys.size()) d.keys.resize(n + 1);
				d.keys[n] = rest;
			}
			else
			{
				places[name] = n;
				if (name.compare(0, 4, "dir:") == 0) dirOf(name);
			}
		}
		for (auto& k : inside) places.erase("game:" + k);
	}

	HomeGrid::Dir& HomeGrid::dirOf(const std::string& id)
	{
		for (auto& d : dirs) if (d.id == id) return d;
		dirs.push_back({ id, "Folder", {}, {} });
		return dirs.back();
	}

	// what is on the home row now, in its slots
	void HomeGrid::sync()
	{
		for (int i = 0; i < (int)home.size(); i++) if (home[i] >= 0) places[tiles[home[i]].id] = i;
	}

	// (written by the worker: the card can take its time, and a tile being put down can't)
	void HomeGrid::save()
	{
		sync();
		std::string s = std::to_string(mSize) + " size\n";
		for (auto& p : places) s += std::to_string(p.second) + " " + p.first + "\n";
		for (auto& d : dirs)
		{
			s += "0 name:" + d.id + " " + d.name + "\n";
			for (size_t i = 0; i < d.keys.size(); i++) if (!d.keys[i].empty()) s += std::to_string(i) + " in:" + d.id + " " + d.keys[i] + "\n";
		}
		{ std::lock_guard<std::mutex> l(jm); unsaved.swap(s); }
		if (mQueued) mQueued();
	}

	// the order file's next text, if there is one, on the card. The text is taken with the file's turn: two workers, each
	// with a text, wrote the same .tmp at once, and the older text could be the one that stayed
	bool HomeGrid::writeUnsaved()
	{
		{ std::lock_guard<std::mutex> l(jm); if (unsaved.empty()) return false; }
		std::lock_guard<std::mutex> turn(wm);
		std::string text;
		{ std::lock_guard<std::mutex> l(jm); text.swap(unsaved); }
		if (!text.empty()) write(text);
		return true;
	}

	void HomeGrid::write(const std::string& text)
	{
		const std::string tmp = orderFile + ".tmp";
		int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
		bool ok = fd >= 0;
		for (size_t at = 0; ok && at < text.size(); )
		{
			ssize_t n = ::write(fd, text.data() + at, text.size() - at);
			if (n < 0 && errno == EINTR) continue;
			if (n <= 0) ok = false; else at += (size_t)n;
		}
		if (fd >= 0) { ok = fsync(fd) == 0 && ok; ok = ::close(fd) == 0 && ok; }
		if (ok && std::rename(tmp.c_str(), orderFile.c_str()) == 0) return;
		fprintf(stderr, "home grid: can't write %s: %s\n", orderFile.c_str(), strerror(errno));
		if (!ok) std::remove(tmp.c_str());
	}

	// ---- what is shown -----------------------------------------------------------------------------------------------
	const HomeGrid::Size& HomeGrid::size() const
	{
		static const Size sizes[3] = { { 7, 4, 104, 1 }, { 5, 3, 144, 2 }, { 4, 2, 204, 2 } };
		return sizes[mSize];
	}

	int HomeGrid::find(const std::string& id) const
	{
		for (int i = 0; i < (int)tiles.size(); i++) if (tiles[i].id == id) return i;
		return -1;
	}

	int HomeGrid::slotOf(int i) const
	{
		auto at = std::find(home.begin(), home.end(), i);
		return at == home.end() || i < 0 ? 0 : (int)(at - home.begin());
	}

	int HomeGrid::freeFrom(int slot) const
	{
		while (slot < (int)home.size() && home[slot] >= 0) slot++;
		return slot;
	}

	// the free slot of its page nearest a slot; with none, the first free one after it
	int HomeGrid::freeNear(int slot) const
	{
		const int n = per(), cols = size().cols, page = slot / n * n, cell = slot - page;
		int best = -1, d0 = 1 << 20;
		for (int i = 0; i < n; i++)
		{
			const int at = page + i;
			const int d = std::abs(i / cols - cell / cols) + std::abs(i % cols - cell % cols);
			if (at != slot && d < d0 && (at >= (int)home.size() || home[at] < 0)) { d0 = d; best = at; }
		}
		return best >= 0 ? best : freeFrom(slot);
	}

	// the folder a shortcut is in, and where in it
	HomeGrid::Dir* HomeGrid::holder(const std::string& id, int* slot)
	{
		if (id.compare(0, 5, "game:")) return nullptr;
		for (auto& d : dirs)
			for (int i = 0; i < (int)d.keys.size(); i++)
				if (!id.compare(5, std::string::npos, d.keys[i])) { if (slot) *slot = i; return &d; }
		return nullptr;
	}

	// a shortcut's entry gone from the home menu and its folders; the game it stands for is never touched
	void HomeGrid::forget(const std::string& id)
	{
		places.erase(id);
		int at = 0;
		if (Dir* d = holder(id, &at))
		{
			d->keys[at].clear();
			while (!d->keys.empty() && d->keys.back().empty()) d->keys.pop_back();
		}
	}

	void HomeGrid::rebuild()
	{
		const std::string sysId = mSys < nSys ? tiles[mSys].id : "", group = lib->openGroup();
		const int was = homeSlot < (int)home.size() ? home[homeSlot] : -1;
		const std::string wasId = was >= 0 ? tiles[was].id : "";
		tiles.clear();
		mMenu.clear();
		std::set<std::string> ids;
		for (int i = 0; i < src->systemCount(); i++)
		{
			rnds::SysInfo s = src->system(i);
			Item it;
			it.made = true;
			it.kind = s.app ? APP : FOLDER;
			it.apps = s.apps;
			it.id = s.id;
			for (int n = 2; !ids.insert(it.id).second; n++) it.id = s.id + "#" + std::to_string(n);
			it.title = s.name;
			it.eyebrow = s.maker;
			it.icon = s.icon;
			it.tint = s.app ? PLATE : blend(BG, rgbOf(s.accent), 0.36f);
			it.resume = s.hasResume && !s.app;
			if (it.kind == FOLDER)
			{
				if (it.resume) it.line = s.resumeTitle;
				it.stat[0] = std::to_string(s.games); it.statLabel[0] = s.apps ? "Apps" : "Games";
				if (!s.apps)
				{
					it.stat[1] = std::to_string(s.played); it.statLabel[1] = "Played";
					it.stat[2] = s.time; it.statLabel[2] = "Play time";
				}
			}
			tiles.push_back(it);
		}
		nSys = (int)tiles.size();
		if (group.empty()) addOwn();	// (a group's row is its systems alone)
		mSys = std::min(std::max(0, mSys), std::max(0, nSys - 1));
		for (int i = 0; i < nSys; i++) if (tiles[i].id == sysId) { mSys = i; break; }
		mHeld = mHeldId.empty() ? -1 : find(mHeldId);
		if (mHeld < 0) { mHeldId.clear(); mFinger = false; }
		games.assign(src->gameCount(), Item());
		mGame = std::min(std::max(0, mGame), std::max(0, (int)games.size() - 1));
		place();
		if (group != mGroup)
		{
			mGroup = group;
			mHeld = -1; mHeldId.clear(); mFinger = false;
			if (mBoard == ON_DIR) mBoard = ON_HOME;
			homeSlot = slotOf(mSys);
		}
		else if (mHeld < 0 && !wasId.empty()) { int i = find(wasId); if (i >= 0 && home[slotOf(i)] == i) homeSlot = slotOf(i); }
	}

	// the shortcuts whose game is there (one that isn't, with its card out, keeps its place for when it is), then the
	// folders
	void HomeGrid::addOwn()
	{
		std::map<std::string, std::pair<int, int>> want;
		std::set<std::string> systems;
		auto ask = [&](const std::string& key)
		{
			if (key.empty() || !want.insert({ key, { -1, -1 } }).second) return;
			systems.insert(key.substr(0, key.find('/')));
		};
		for (auto& p : places) if (p.first.compare(0, 5, "game:") == 0) ask(p.first.substr(5));
		for (auto& d : dirs) for (auto& k : d.keys) ask(k);
		if (mHeldId.compare(0, 5, "game:") == 0) ask(mHeldId.substr(5));
		for (int s = 0; s < lib->shelfCount() && !want.empty(); s++)
		{
			const Shelf& sh = lib->shelf(s);
			if (sh.favorites || !sh.group.empty() || (!sh.apps && !systems.count(sh.def.id))) continue;
			for (int g = 0; g < (int)sh.games.size(); g++)
			{
				if (sh.apps && (g >= (int)sh.appDefs.size() || !systems.count(sh.appDefs[g].id))) continue;
				auto w = want.find((sh.apps ? sh.appDefs[g].id : sh.def.id) + "/" + sh.games[g].rel);
				if (w != want.end() && w->second.first < 0) w->second = { s, g };
			}
		}
		std::map<std::string, int> at;
		for (auto& w : want)
		{
			if (w.second.first < 0) continue;
			Item it;
			it.shelf = w.second.first; it.game = w.second.second;
			it.kind = lib->shelf(it.shelf).apps ? APP : GAME;
			it.id = "game:" + w.first;
			at[w.first] = (int)tiles.size();
			tiles.push_back(it);
		}
		for (auto& d : dirs)
		{
			Item it;
			it.made = true;
			it.kind = DIR;
			it.id = d.id;
			it.title = d.name;
			it.eyebrow = "Folder";
			it.tint = blend(BG, banana(), 0.24f);
			int n[2] = { 0, 0 };
			d.at.assign(d.keys.size(), -1);
			for (size_t i = 0; i < d.keys.size(); i++)
			{
				auto a = at.find(d.keys[i]);
				if (a == at.end()) continue;
				d.at[i] = a->second;
				n[tiles[a->second].kind == APP]++;
				if (it.inside.size() < 4) it.inside.push_back(a->second);
			}
			if (it.inside.empty()) it.line = "Nothing in it yet";
			it.stat[0] = std::to_string(n[0]); it.statLabel[0] = "Games";
			it.stat[1] = std::to_string(n[1]); it.statLabel[1] = "Apps";
			tiles.push_back(it);
		}
	}

	// every tile in the slot it was left in; one never placed, or whose slot is taken, in the first free slot
	void HomeGrid::place()
	{
		home.clear();
		std::vector<int> rest;
		std::set<int> kept;		// the slots of shortcuts whose game isn't there now
		auto put = [&](int slot, int i) { if (slot >= (int)home.size()) home.resize(slot + 1, -1); home[slot] = i; };
		for (int i = 0; i < (int)tiles.size(); i++)
		{
			auto p = places.find(tiles[i].id);
			if (p == places.end() && tiles[i].shelf >= 0) continue;	// (in a folder, or picked up and not put down yet)
			if (p != places.end() && (p->second >= (int)home.size() || home[p->second] < 0)) put(p->second, i);
			else rest.push_back(i);
		}
		if (rest.empty()) return;
		if (lib->openGroup().empty())
			for (auto& p : places) if (p.first.compare(0, 5, "game:") == 0 && find(p.first) < 0) kept.insert(p.second);
		int slot = 0;
		for (int i : rest) { while (kept.count(slot) || (slot < (int)home.size() && home[slot] >= 0)) slot++; put(slot, i); }
	}

	void HomeGrid::fillGame(Item& it, const rnds::GameInfo& g, bool app)
	{
		it.made = true;
		it.kind = app ? APP : GAME;
		it.title = g.title;
		it.eyebrow = g.sub;
		it.rom = g.rom;
		it.art = !g.box.empty() ? g.box : !g.label.empty() ? g.label : g.cart;
		it.icon = g.icon;
		it.tint = blend(BG, rgbOf(g.accent), 0.36f);
		if (app) { it.eyebrow = "Apps"; it.art.clear(); return; }
		it.fav = g.fav;
		it.line = g.achLabel;
		it.stat[0] = g.plays; it.statLabel[0] = "Times played";
		it.stat[1] = g.last; it.statLabel[1] = "Last played";
		it.stat[2] = g.time; it.statLabel[2] = "Play time";
	}

	HomeGrid::Item& HomeGrid::gameItem(int i)
	{
		Item& it = games[i];
		if (!it.made) fillGame(it, src->game(i), inApps());
		return it;
	}

	HomeGrid::Item& HomeGrid::tileItem(int i)
	{
		Item& it = tiles[i];
		if (it.made) return it;
		const int was = lib->currentShelf();
		lib->openLibrary(it.shelf);
		fillGame(it, src->game(it.game), it.kind == APP);
		lib->openLibrary(was);
		return it;
	}

	int HomeGrid::itemAt(int slot) const
	{
		if (slot < 0) return -1;
		if (mBoard == ON_GAMES) return slot < (int)games.size() ? slot : -1;
		static const std::vector<int> none;
		const std::vector<int>& v = mBoard == ON_HOME ? home : mDir < (int)dirs.size() ? dirs[mDir].at : none;
		return slot < (int)v.size() && v[slot] != mHeld ? v[slot] : -1;	// (a held tile isn't where it was)
	}

	const HomeGrid::Item* HomeGrid::chosen()
	{
		if (mHeld >= 0) return &tileItem(mHeld);
		if (mBoard == ON_GAMES) return games.empty() ? nullptr : &gameItem(mGame);
		if (tiles.empty()) return nullptr;
		int i = itemAt(cursor());
		if (i < 0 && mBoard == ON_DIR && mDir < (int)dirs.size()) i = find(dirs[mDir].id);
		return i < 0 ? &blank : &tileItem(i);
	}

	bool HomeGrid::usable(int slot) const
	{
		return mHeld >= 0 || itemAt(slot) >= 0 || (mBoard == ON_HOME && mGroup.empty() && !tiles.empty());
	}

	int HomeGrid::pages() const
	{
		const int c = cursor() / per() + 1;
		if (mBoard == ON_GAMES) return std::max(1, ((int)games.size() + per() - 1) / per());
		int n = mBoard == ON_HOME ? (int)home.size() : mDir < (int)dirs.size() ? (int)dirs[mDir].at.size() : 0;
		while (n > 0 && itemAt(n - 1) < 0) n--;
		const int full = std::max(1, (n + per() - 1) / per());
		if (mBoard == ON_HOME && mHeld >= 0) return std::max(c, full + 1);	// (an empty page to start)
		if (mHeld >= 0 || (mBoard == ON_HOME && mGroup.empty())) return std::max(c, n / per() + 1);	// (room left on the last one)
		return std::max(c, full);
	}

	HomeGrid::Rect HomeGrid::cellAt(int cell) const
	{
		const Size& z = size();
		float cw = GW / z.cols, ch = GH / z.rows;
		return { GX + (cell % z.cols) * cw, GY + (cell / z.cols) * ch, cw, ch };
	}

	HomeGrid::Rect HomeGrid::tileAt(int slot) const
	{
		Rect c = cellAt(slot % per());
		const float t = size().tile, name = mSize == 2 ? 34 : 0;	// (large tiles have their name under them)
		return { std::round(c.x + (c.w - t) / 2), std::round(c.y + (c.h - t - name) / 2), t, t };
	}

	// ---- moving ------------------------------------------------------------------------------------------------------
	void HomeGrid::select(int slot)
	{
		int i = itemAt(slot);
		if (mBoard == ON_GAMES)
		{
			if (i < 0) return;
			if (i != mGame) bannerAt = now;
			mGame = i;
			src->selectGame(i);
			return;
		}
		int& at = mBoard == ON_DIR ? dirSlot : homeSlot;
		if (at != slot && mHeld < 0) bannerAt = now;	// (a held tile stays the chosen one)
		at = slot;
		if (mBoard == ON_DIR || mHeld >= 0 || i < 0 || i >= nSys) return;
		mSys = i;
		src->selectSystem(i);
	}

	void HomeGrid::snap()
	{
		const int c = cursor(), p = c / per();
		Rect r = tileAt(c);
		pageF[mBoard] = (float)p;
		selX = r.x + p * W; selY = r.y;
	}

	bool HomeGrid::step(int dx, int dy)
	{
		const int c = cursor(), n = per(), cols = size().cols, rows = size().rows;
		const int page = c / n, row = c % n / cols, col = c % cols;
		// the usable slot of a page nearest a place, columns weighing less than rows
		auto nearest = [&](int p, int r0, int c0) -> int
		{
			int best = -1, d0 = 1 << 20;
			for (int i = 0; i < n; i++)
			{
				int d = std::abs(i / cols - r0) * 16 + std::abs(i % cols - c0);
				if (d < d0 && usable(p * n + i)) { d0 = d; best = p * n + i; }
			}
			return best;
		};
		if (dy)
		{
			for (int r = row + dy; r >= 0 && r < rows; r += dy)
			{
				int best = -1;
				for (int k = 0; k < cols; k++)
					if (usable((page * n) + r * cols + k) && (best < 0 || std::abs(k - col) < std::abs(best - col))) best = k;
				if (best >= 0) { select(page * n + r * cols + best); return true; }
			}
			if (dy < 0 && mHeld < 0 && mBoard == ON_HOME) { mBar = col * BAR_N / cols; return true; }
			return false;
		}
		for (int k = col + dx; k >= 0 && k < cols; k += dx)
			if (usable(page * n + row * cols + k)) { select(page * n + row * cols + k); return true; }
		for (int p = page + dx; p >= 0 && p < pages(); p += dx)
		{
			int to = nearest(p, row, dx > 0 ? 0 : cols - 1);
			if (to >= 0) { select(to); return true; }
		}
		return false;
	}

	// a page on or back, to the same place on it
	bool HomeGrid::turn(int dir)
	{
		const int c = cursor(), n = per(), cols = size().cols;
		for (int p = c / n + dir; p >= 0 && p < pages(); p += dir)
		{
			int best = -1, d0 = 1 << 20;
			for (int i = 0; i < n; i++)
			{
				int d = std::abs(i / cols - c % n / cols) + std::abs(i % cols - c % cols);
				if (d < d0 && usable(p * n + i)) { d0 = d; best = p * n + i; }
			}
			if (best >= 0) { select(best); return true; }
		}
		return false;
	}

	void HomeGrid::resize(int to)
	{
		to = std::min(2, std::max(0, to));
		if (to == mSize) return;
		mSize = to;
		glides.clear();
		save();
		snap();
	}

	// Back on the home menu. What was started from it, or is being done on it (a tile held, a shortcut or an empty slot
	// chosen, a folder open), stays as it is when the system asked for is the one it was on
	void HomeGrid::setHome(int sys)
	{
		const int i = mBoard == ON_HOME ? itemAt(homeSlot) : -1;
		if (mBack || (mView == rnds::UI::HOME && mBoard != ON_GAMES && sys == mSys && (mHeld >= 0 || i < 0 || i >= nSys)))
		{
			mView = rnds::UI::HOME;
			launchAt = -1;
			if (nSys) src->selectSystem(mSys);
			snap();
			return;
		}
		letGo();
		mSys = std::min(std::max(0, sys), std::max(0, nSys - 1));
		mView = rnds::UI::HOME;
		mBoard = ON_HOME;
		mBar = -1;
		mMenu.clear();
		folderAt = -1e9; folderOpening = false;
		launchAt = -1;
		homeSlot = slotOf(mSys);
		if (nSys) src->selectSystem(mSys);
		snap();
	}

	void HomeGrid::setLibrary(int sys, int game)
	{
		const bool back = mBack;
		setHome(sys);
		if (back) return;
		letGo();
		mMenu.clear();
		mBar = -1;
		mSys = std::min(std::max(0, sys), std::max(0, nSys - 1));
		homeSlot = slotOf(mSys);
		showGames(game);
		folderAt = -1e9;
	}

	// the folder of the library's current system, on a game
	void HomeGrid::showGames(int game)
	{
		mView = rnds::UI::LIBRARY;
		mBoard = ON_GAMES;
		folderSlot = homeSlot;
		folderOpening = true;
		folderAt = bannerAt = now;
		games.assign(src->gameCount(), Item());
		mGame = std::min(std::max(0, game), std::max(0, (int)games.size() - 1));
		if (!games.empty()) src->selectGame(mGame);
		snap();
	}

	void HomeGrid::dataChanged()
	{
		const bool held = mHeld >= 0;
		mBar = -1;
		glides.clear();
		rebuild();
		if (mHeld < 0) mDown = false;
		if (held && mHeld < 0) bannerAt = now;
		snap();
	}

	// the chosen tile opened: a folder, a game, an app, or an empty slot (a new folder there)
	bool HomeGrid::open()
	{
		if (mBoard == ON_GAMES)
		{
			if (games.empty()) return false;
			if (inApps()) { mAskGame = mGame; mTapKey = "app"; }
			else startLaunch(mGame);
			return true;
		}
		const int i = itemAt(cursor());
		if (i < 0)
		{
			if (mBoard != ON_HOME || !usable(homeSlot)) return false;
			mNaming.clear(); mNameSlot = homeSlot;
			mTapKey = "name";
			return true;
		}
		if (tiles[i].kind == DIR)
		{
			for (mDir = 0; dirs[mDir].id != tiles[i].id; ) mDir++;
			mBoard = ON_DIR;
			dirSlot = 0;
			while (dirSlot < (int)dirs[mDir].at.size() && dirs[mDir].at[dirSlot] < 0) dirSlot++;
			if (dirSlot >= (int)dirs[mDir].at.size()) dirSlot = 0;
			folderSlot = homeSlot;
			folderAt = bannerAt = now; folderOpening = true;
			mSound = "folder";
			snap();
			return true;
		}
		if (i >= nSys)
		{
			lib->openLibrary(tiles[i].shelf);
			mBack = true;
			if (tiles[i].kind == APP) { mAskGame = tiles[i].game; mTapKey = "app"; }
			else startLaunch(tiles[i].game);
			return true;
		}
		int g = src->openLibrary(mSys);
		if (tiles[i].kind == APP) startLaunch(g);
		else { showGames(g); mSound = "folder"; }
		return true;
	}

	void HomeGrid::close()
	{
		if (mBoard == ON_GAMES) src->backToHome();
		mBoard = ON_HOME;
		mView = rnds::UI::HOME;
		folderAt = bannerAt = now; folderOpening = false;
		snap();
	}

	void HomeGrid::startLaunch(int game)
	{
		if (game < 0) return;
		launchGame = game;
		launchAt = now;
		cued = false;
		mView = rnds::UI::LAUNCH;
	}

	// The chosen tile picked up. One from a system's folder becomes a shortcut to it, held over the home menu (the one it
	// has already, if it has one); nothing changes until it is put down
	bool HomeGrid::pickUp(bool finger)
	{
		if (mHeld >= 0 || mView == rnds::UI::LAUNCH) return false;
		bool lifted = false;
		if (mBoard == ON_GAMES)
		{
			const std::string key = games.empty() ? "" : lib->gameKey(mGame);
			if (key.empty() || key.find('\n') != std::string::npos) return false;
			const std::string sys = mSys < nSys ? tiles[mSys].id : "";
			if (!lib->openGroup().empty()) { mSys = std::max(0, lib->leaveGroup(mSys)); nSys = 0; }	// (another row: mSys as given)
			mGroup.clear();
			src->backToHome();
			mBoard = ON_HOME;
			mView = rnds::UI::HOME;
			mHeldId = "game:" + key;
			lifted = true;
			rebuild();
			if (nSys) src->selectSystem(mSys);
			if (mHeld < 0) { homeSlot = slotOf(mSys); close(); return false; }
			const int page = slotOf(mSys) / per() * per();
			homeSlot = places.count(mHeldId) ? slotOf(mHeld) : freeFrom(page);
			folderAt = now; folderOpening = false;
			snap();
		}
		else
		{
			const int i = itemAt(cursor());
			if (i < 0) return false;
			mHeld = i;
			mHeldId = tiles[i].id;
		}
		mSound = "pickup";
		mFinger = finger;
		mLifted = lifted; mMoved = false;
		edgeAt = -1;
		return true;
	}

	// a held tile out of its open folder, over the home menu
	void HomeGrid::takeOut()
	{
		if (mHeld < 0 || mBoard != ON_DIR) return;
		homeSlot = freeNear(folderSlot);
		edgeAt = -1;
		close();
	}

	// no tile held any more: each is where the places say
	void HomeGrid::letGo()
	{
		if (mHeld < 0) return;
		const std::string id = mHeldId;
		int at = 0;
		Dir* d = holder(id, &at);
		if (mBoard == ON_DIR) dirSlot = at;
		else homeSlot = d ? slotOf(find(d->id)) : places.count(id) || mHeld < nSys || tiles[mHeld].kind == DIR ? slotOf(mHeld) : slotOf(mSys);
		mHeld = -1; mHeldId.clear();
		mFinger = false;
		rebuild();
		bannerAt = now;
	}

	// The held tile put down where the cursor is, or back. On a folder of the owner's it goes inside; on another tile the
	// two change places
	void HomeGrid::drop(bool keep)
	{
		if (mHeld < 0) return;
		const std::string id = mHeldId;
		const int held = mHeld, to = cursor(), other = itemAt(to);
		const std::string otherId = other >= 0 ? tiles[other].id : "";
		const Rect from = heldAt();
		int at = 0;
		Dir* d = holder(id, &at);
		mSound = "drop";
		if (!keep) letGo();
		else if (mBoard == ON_DIR)
		{
			if (!d) return;
			if (to >= (int)d->keys.size()) d->keys.resize(to + 1);
			std::swap(d->keys[at], d->keys[to]);
			while (!d->keys.empty() && d->keys.back().empty()) d->keys.pop_back();
		}
		else
		{
			sync();
			if (other >= 0 && tiles[other].kind == DIR && tiles[held].shelf >= 0)
			{
				forget(id);
				Dir& in = dirOf(otherId);
				auto gap = std::find(in.keys.begin(), in.keys.end(), std::string());
				if (gap != in.keys.end()) *gap = id.substr(5); else in.keys.push_back(id.substr(5));
			}
			else
			{
				const auto p = places.find(id);
				const int back = p != places.end() ? p->second : freeNear(to);
				if (other >= 0) places[otherId] = back;
				if (d) forget(id);
				places[id] = to;
			}
		}
		if (keep)
		{
			mHeld = -1; mHeldId.clear();
			mFinger = false;
			glides.clear();
			home.clear();	// (the places are the truth now)
			rebuild();
			save();
			bannerAt = now;
			select(cursor());
			if (!otherId.empty()) { Rect r = tileAt(to); glides.push_back({ otherId, r.x + to / per() * W, r.y }); }
		}
		glides.push_back({ id, from.x + pageF[mBoard] * W, from.y });
		glideAt = now;
	}

	// ---- the X menu --------------------------------------------------------------------------------------------------
	bool HomeGrid::openMenu()
	{
		mMenu.clear();
		mMenuAt = 0;
		const int i = itemAt(cursor());
		if (i < 0) return false;
		if (mBoard == ON_GAMES)
		{
			if (inApps()) return false;
			if (!lib->parentalOn()) mMenu.push_back({ "options", "Game options" });
			mMenu.push_back({ "fav", gameItem(i).fav ? "Remove from Favorites" : "Add to Favorites" });
			mMenu.push_back({ "add", "Put on the home menu" });
			return true;
		}
		if (i < nSys) return false;
		if (tiles[i].kind == DIR)
		{
			mMenu.push_back({ "rename", "Rename folder" });
			mMenu.push_back({ "unfold", "Remove folder, keep what's in it" });
			return true;
		}
		if (tiles[i].kind == GAME)
		{
			if (!lib->parentalOn()) mMenu.push_back({ "options", "Game options" });
			mMenu.push_back({ "fav", tileItem(i).fav ? "Remove from Favorites" : "Add to Favorites" });
		}
		if (mBoard == ON_DIR) mMenu.push_back({ "out", "Take out of this folder" });
		mMenu.push_back({ "remove", tiles[i].kind == APP ? "Remove shortcut, keep the app" : "Remove shortcut, keep the game" });
		return true;
	}

	void HomeGrid::choose(int row)
	{
		if (row < 0 || row >= (int)mMenu.size()) return;
		const std::string what = mMenu[row].what;
		mMenu.clear();
		const int i = itemAt(cursor());
		if (i < 0) return;
		if (what == "add") { pickUp(false); return; }
		if (mBoard == ON_GAMES)
		{
			if (what == "fav") { src->toggleGameFav(i); games[i].made = false; }
			else { mAskGame = i; mTapKey = what; }
			return;
		}
		const std::string id = tiles[i].id;
		if (what == "options")
		{
			lib->openLibrary(tiles[i].shelf);
			mBack = true;
			mAskGame = tiles[i].game;
			mTapKey = what;
			return;
		}
		if (what == "fav")
		{
			const int was = lib->currentShelf();
			lib->openLibrary(tiles[i].shelf);
			src->toggleGameFav(tiles[i].game);
			lib->openLibrary(was);
			tiles[i].made = false;
			return;
		}
		if (what == "rename") { mNaming = id; mTapKey = "name"; return; }
		sync();
		if (what == "remove") forget(id);
		else if (what == "out") { forget(id); places[id] = freeFrom(homeSlot); }
		else if (what == "unfold")
		{
			// what was in it goes where it was, and into the free slots after it: the games that are there first
			auto d = std::find_if(dirs.begin(), dirs.end(), [&](const Dir& e) { return e.id == id; });
			home[homeSlot] = -1;
			places.erase(id);
			for (int gone = 0; gone < 2; gone++)
				for (size_t k = 0; k < d->keys.size(); k++)
				{
					if (d->keys[k].empty() || (d->at[k] < 0) != (gone == 1)) continue;
					const int to = freeFrom(homeSlot);
					if (to >= (int)home.size()) home.resize(to + 1, -1);
					home[to] = i;	// (taken)
					places["game:" + d->keys[k]] = to;
				}
			dirs.erase(d);
			mDir = 0;
		}
		home.clear();
		rebuild();
		save();
		bannerAt = now;
		select(cursor());
		if (mBoard == ON_DIR && itemAt(dirSlot) < 0)	// (its neighbour, in a folder with a hole there now)
			for (int s = (int)dirs[mDir].at.size() - 1; s >= 0; s--) if (itemAt(s) >= 0 && (itemAt(dirSlot) < 0 || s >= dirSlot)) dirSlot = s;
		if (mBoard == ON_DIR && pageF[ON_DIR] >= pages()) snap();
	}

	std::string HomeGrid::askedName() const
	{
		for (auto& d : dirs) if (d.id == mNaming) return d.name;
		return "";
	}

	// the name typed for a folder: a new one in the slot it was asked for, or another name for one there is
	void HomeGrid::named(const std::string& typed)
	{
		std::string name;
		for (char c : typed) if ((unsigned char)c >= ' ') name += c;
		const size_t a = name.find_first_not_of(' ');
		if (a == std::string::npos) return;
		name = name.substr(a, name.find_last_not_of(' ') - a + 1);
		sync();
		std::string id = mNaming;
		if (id.empty())
		{
			int n = 1;
			for (auto& d : dirs) n = std::max(n, atoi(d.id.c_str() + 4) + 1);
			id = "dir:" + std::to_string(n);
			places[id] = freeFrom(mNameSlot);
			homeSlot = places[id];
		}
		dirOf(id).name = name;
		home.clear();
		rebuild();
		save();
		bannerAt = now;
	}

	bool HomeGrid::takesPress() const
	{
		if (mView == rnds::UI::LAUNCH) return false;
		if (mBar >= 0 || mHeld >= 0 || !mMenu.empty() || mBoard != ON_HOME) return true;
		const int i = itemAt(homeSlot);
		return (i < 0 && usable(homeSlot)) || i >= nSys;
	}

	bool HomeGrid::press(Button b)
	{
		using UI = rnds::UI;
		if (mView == UI::LAUNCH) return false;
		mDown = mBack = false;
		const int dx = b == UI::LEFT ? -1 : b == UI::RIGHT ? 1 : 0, dy = b == UI::UP ? -1 : b == UI::DOWN ? 1 : 0;
		if (!mMenu.empty())
		{
			if (dy) { int to = mMenuAt + dy; if (to < 0 || to >= (int)mMenu.size()) return false; mMenuAt = to; return true; }
			if (b == UI::A) { choose(mMenuAt); return true; }
			if (b == UI::B || b == UI::X) { mMenu.clear(); return true; }
			return false;
		}
		if (mBar >= 0)
		{
			if (dx) { int to = mBar + dx; if (to < 0 || to >= BAR_N) return false; mBar = to; return true; }
			if (b == UI::A) { activate({ BAR, mBar }); return true; }
			if (b == UI::DOWN || b == UI::B) { mBar = -1; return true; }
			return false;
		}
		mFinger = false;	// (a tile held by a finger is the buttons' now)
		if (dx || dy) return step(dx, dy);
		if (b == UI::L) return turn(-1);
		if (b == UI::R) return turn(1);
		if (mHeld >= 0)
		{
			if (b == UI::A || b == UI::Y) { drop(true); return true; }
			if (b == UI::B) { drop(false); return true; }
			if (b == UI::X && mBoard == ON_DIR) { takeOut(); return true; }
			return false;
		}
		if (b == UI::A) return open();
		if (b == UI::B) { if (mBoard == ON_HOME) return false; close(); return true; }
		if (b == UI::Y) return pickUp(false);
		if (b != UI::X) return false;
		const int i = itemAt(homeSlot);
		if (mBoard != ON_HOME || i < 0 || i >= nSys) return openMenu();
		if (!tiles[i].resume) return false;
		int g = src->resumeGame(mSys);
		if (g < 0) return false;
		showGames(g);
		folderAt = -1e9;
		startLaunch(g);
		return true;
	}

	// ---- touch -------------------------------------------------------------------------------------------------------
	HomeGrid::Rect HomeGrid::menuAt() const
	{
		const float h = 74 + mMenu.size() * 82 + 10;
		return { 150, std::round(GY + (GH - h) / 2), W - 300, h };
	}

	HomeGrid::Rect HomeGrid::rowAt(int i) const
	{
		const Rect m = menuAt();
		return { m.x + 22, m.y + 74 + i * 82, m.w - 44, 66 };
	}

	HomeGrid::Hit HomeGrid::hit(float x, float y) const
	{
		if (!mMenu.empty())
		{
			if (y >= FOOT_Y - 8) return { x >= 489 ? CHIP_A : CHIP_Y, 0 };
			for (int i = 0; i < (int)mMenu.size(); i++) if (rowAt(i).has(x, y)) return { ROW, i };
			return menuAt().has(x, y) ? Hit() : Hit{ OUTSIDE, 0 };
		}
		if (y < GY - 4)
		{
			if (mHeld >= 0 && mBoard == ON_DIR) return { CLOSE, 0 };	// (the whole bar takes the held tile out)
			if (Rect{ 744, 0, 96, GY }.has(x, y)) return { SMALLER, 0 };
			if (Rect{ 840, 0, 120, GY }.has(x, y)) return { LARGER, 0 };
			if (mBoard != ON_HOME) return x < 230 ? Hit{ CLOSE, 0 } : Hit();
			int n = (int)((x - 12) / 96);
			return x >= 12 && n < BAR_N ? Hit{ BAR, n } : Hit();
		}
		if (y >= FOOT_Y - 8) return { x >= 489 ? CHIP_A : x >= 279 || mHeld >= 0 ? CHIP_Y : CHIP_X, 0 };
		if (y >= MARK_Y - 6) return Hit();
		const Size& z = size();
		int col = (int)((x - GX) / (GW / z.cols)), row = (int)((y - GY) / (GH / z.rows));
		if (x < GX || col >= z.cols || row < 0 || row >= z.rows) return Hit();
		const int page = cursor() / per();
		return { TILE, page * per() + row * z.cols + col };
	}

	bool HomeGrid::activate(const Hit& h)
	{
		switch (h.spot)
		{
		case BAR: mTapKey = h.n == 0 ? "start" : "select"; return true;
		case SMALLER: resize(mSize - 1); return true;
		case LARGER: resize(mSize + 1); return true;
		case CLOSE: if (mHeld >= 0) takeOut(); else close(); return true;
		case ROW: choose(h.n); return true;
		case OUTSIDE: mMenu.clear(); return true;
		case CHIP_X: return press(rnds::UI::X);
		case CHIP_Y: return press(mHeld >= 0 || !mMenu.empty() ? rnds::UI::B : rnds::UI::Y);	// (Put back, Back)
		case TILE:
			if (!usable(h.n)) return false;
			if (mHeld >= 0) { select(h.n); drop(true); return true; }
			if (h.n != cursor()) { select(h.n); return true; }
			[[fallthrough]];
		case CHIP_A:
			if (takesPress()) return press(rnds::UI::A);
			mTapKey = "a";	// (the host opens its own pages' tiles, and a group's)
			return true;
		default: return false;
		}
	}

	bool HomeGrid::touch(int screen, float x, float y, bool down)
	{
		if (screen != 1 || mView == rnds::UI::LAUNCH) { mDown = false; return false; }
		x /= u; y /= u;
		if (down)
		{
			mDown = true; mDrag = false;
			mBar = -1;
			mBack = false;
			downX = fx = x; downY = fy = y; downAt = now;
			downPage = pageF[mBoard];
			mPress = hit(x, y);
			return true;
		}
		if (!mDown) return false;
		mDown = false;
		if (mFinger)
		{
			// (one lifted out of a system's folder and let go at once waits for a place to be tapped)
			if (mLifted && !mMoved) { mFinger = false; return true; }
			if (outside()) takeOut();	// (let go on the bar: it lands beside its folder)
			drop(hit(x, y).spot != CHIP_Y);
			return true;
		}
		if (mDrag)
		{
			mDrag = false;
			const float d = x - downX;
			const bool flick = std::fabs(d) > 40 && now - downAt < 260;
			if (std::fabs(d) > W / 4 || flick) turn(d < 0 ? 1 : -1);
			return true;
		}
		Hit h = mPress;
		mPress = Hit();
		if (h.spot != NOWHERE && h == hit(x, y)) activate(h);
		return true;
	}

	bool HomeGrid::touchMove(int screen, float x, float y)
	{
		if (screen != 1 || !mDown) return false;
		x /= u; y /= u;
		fx = x; fy = y;
		if (mFinger)
		{
			if (!mMoved && std::fabs(x - downX) < 16 && std::fabs(y - downY) < 16) return true;
			mMoved = true;
			Hit h = hit(x, y);
			if (h.spot == TILE) select(h.n);
			const bool edge = x < 36 || x > W - 36 || outside();
			if (!edge) edgeAt = -1; else if (edgeAt < 0) edgeAt = now;
			return true;
		}
		if (!mDrag && std::fabs(x - downX) > 16 && downY >= GY && downY < MARK_Y && mHeld < 0 && mMenu.empty()) { mDrag = true; mPress = Hit(); }
		if (mDrag)
		{
			float p = downPage - (x - downX) / W, end = (float)(pages() - 1);
			if (p < 0) p *= 0.3f; else if (p > end) p = end + (p - end) * 0.3f;	// (nothing further: it gives a little)
			pageF[mBoard] = p;
			return true;
		}
		if (mPress.spot != NOWHERE && !(hit(x, y) == mPress)) { mPress = Hit(); return true; }
		return false;
	}

	void HomeGrid::touchCancel()
	{
		mDown = mDrag = false;
		mPress = Hit();
		mMenu.clear();
		if (mView != rnds::UI::LAUNCH) mBack = false;
		drop(false);
	}

	// ---- time --------------------------------------------------------------------------------------------------------
	float HomeGrid::folderP() const
	{
		float t = motion() ? ease(clamp01((now - folderAt) / FOLDER_MS)) : 1;
		return folderOpening ? t : 1 - t;
	}

	void HomeGrid::update(double t)
	{
		// (the first frame after a rest starts the movement, it doesn't skip most of it)
		const double dt = last > 0 && t - last < 100 ? std::min(50.0, t - last) : 16;
		last = now = t;
		{
			std::lock_guard<std::mutex> l(jm);
			for (auto& d : doneTex) { queued.erase(d.first); arts[d.first] = d.second; artOrder.push_back(d.first); }
			doneTex.clear();
			while (jobs.size() > 64) { queued.erase(jobs.front().key); jobs.pop_front(); }
		}
		while (arts.size() > 96 && !artOrder.empty()) { arts.erase(artOrder.front()); artOrder.pop_front(); }

		if (mDown && !mDrag && !mFinger && mHeld < 0 && mPress.spot == TILE && now - downAt >= HOLD && itemAt(mPress.n) >= 0)
		{
			select(mPress.n);
			mPress = Hit();
			pickUp(true);
		}
		if (mFinger && edgeAt >= 0 && now - edgeAt >= EDGE)
		{
			if (outside()) takeOut();	// (kept on the bar: the finger goes on over the home menu)
			else { turn(fx < W / 2 ? -1 : 1); edgeAt = now; }
		}
		if (!glides.empty() && (!motion() || now - glideAt >= GLIDE_MS)) glides.clear();

		const int c = cursor(), p = c / per();
		Rect r = tileAt(c);
		auto towards = [&](float& v, float to, double tau, float near)
		{
			v = motion() ? v + (to - v) * (float)(1 - std::exp(-dt / tau)) : to;
			if (std::fabs(to - v) < near) v = to;
		};
		if (!mDrag) towards(pageF[mBoard], (float)p, 55, 0.001f);
		towards(selX, r.x + p * W, 32, 0.6f);
		towards(selY, r.y, 32, 0.6f);

		if (launchAt >= 0)
		{
			const double e = now - launchAt;
			if (!cued && e >= SHUT_FROM) { cued = true; src->cue("insert"); }
			if (e >= (motion() ? LAUNCH_MS : SHUT_FROM)) { launchAt = -1; src->launch(launchGame); }
		}
	}

	// update() ends a movement before the main loop asks: without mMidway the panels kept the frame before the last
	// one (the old header, the selection cropped, the closing panel's border round the tile)
	bool HomeGrid::animating() const { return mMidway || moving(); }

	bool HomeGrid::moving() const
	{
		if (launchAt >= 0) return true;
		const int c = cursor(), p = c / per();
		Rect r = tileAt(c);
		if ((!mDrag && pageF[mBoard] != p) || selX != r.x + p * W || selY != r.y) return true;
		if (!glides.empty()) return true;
		return motion() && (now - folderAt < FOLDER_MS || now - bannerAt < BANNER_MS);
	}

	int HomeGrid::nextWake() const
	{
		if (animating()) return 0;
		{
			std::lock_guard<std::mutex> l(const_cast<std::mutex&>(jm));
			if (!doneTex.empty()) return 0;
		}
		// a finger resting on a tile (picked up soon) or a held tile at the edge (the page turns)
		if (mFinger && edgeAt >= 0) return std::max(1, (int)std::ceil(edgeAt + EDGE - now));
		if (mDown && !mDrag && mHeld < 0 && mPress.spot == TILE && itemAt(mPress.n) >= 0) return std::max(1, (int)std::ceil(downAt + HOLD - now));
		return -1;
	}

	void HomeGrid::trim()
	{
		arts.clear(); artOrder.clear(); texts.clear(); boxes.clear();
	}

	// ---- pictures: the worker fits them ------------------------------------------------------------------------------
	bool HomeGrid::workOnce()
	{
		if (writeUnsaved()) return true;
		Job j;
		{
			std::lock_guard<std::mutex> l(jm);
			if (jobs.empty()) return false;
			j = jobs.back();
			jobs.pop_back();
		}
		rnds::Bitmap b;
		auto pixels = [&](const rnds::Bitmap& p, int unit)	// whole-number scaling, the art's pixels stay square
		{
			int k = std::max(1, (int)std::lround(j.zoom * unit * u));
			if (std::max(p.w, p.h) * k > j.box)
			{
				float w, h;
				rnds::containSize(p.w, p.h, j.box, j.box, w, h);
				return rnds::resize(p, std::max(1, (int)w), std::max(1, (int)h));
			}
			return rnds::resizeNearest(p, p.w * k, p.h * k);
		};
		if (!j.rom.empty())
		{
			b = rnds::romIcon(j.rom);
			if (!b.empty()) b = pixels(b, 2);
		}
		if (b.empty() && !j.art.empty())
		{
			b = rnds::decodeFile(j.art);
			if (!b.empty())
			{
				if (j.whole)
				{
					float w, h;
					rnds::containSize(b.w, b.h, j.box, j.box, w, h);
					b = rnds::resize(b, std::max(1, (int)w), std::max(1, (int)h));
				}
				else
				{
					b = rnds::cover(b, j.box, j.box);
					rnds::Bitmap m = rnds::paintMask(b.w, b.h, 10 * u);	// (the tile's rounded corners)
					for (size_t i = 0; i < m.px.size() && i * 4 + 3 < b.px.size(); i++)
						b.px[i * 4 + 3] = (uint8_t)(b.px[i * 4 + 3] * m.px[i] / 255);
				}
			}
		}
		if (b.empty() && !j.icon.empty())
		{
			b = rnds::decodeFile(j.icon);
			if (b.w > 64 || b.h > 64)
			{
				float w, h;
				rnds::containSize(b.w, b.h, j.box * 9 / 10, j.box * 9 / 10, w, h);
				b = rnds::resize(b, std::max(1, (int)w), std::max(1, (int)h));
			}
			else if (!b.empty()) b = pixels(trimmed(b), 1);
		}
		rnds::TexPtr t = b.empty() ? nullptr : be->upload(b, false);
		{
			std::lock_guard<std::mutex> l(jm);
			doneTex.push_back({ j.key, t });
		}
		if (mFinished) mFinished();
		return true;
	}

	const rnds::TexPtr* HomeGrid::art(const Item& it, float box, int zoom, bool whole)
	{
		std::string key = it.rom + "|" + it.art + "|" + it.icon + "|" + std::to_string((int)box) + (whole ? "w" : "");
		auto f = arts.find(key);
		if (f != arts.end()) return &f->second;
		{
			std::lock_guard<std::mutex> l(jm);
			if (!queued.insert(key).second) return nullptr;
			Job j;
			j.key = key; j.art = it.art; j.rom = it.rom; j.icon = it.icon;
			j.box = (int)X(box); j.zoom = zoom; j.whole = whole;
			jobs.push_back(std::move(j));
		}
		if (mQueued) mQueued();
		return nullptr;
	}

	// ---- drawing -----------------------------------------------------------------------------------------------------
	void HomeGrid::fill(float x, float y, float w, float h, uint32_t rgb)
	{
		be->fill(X(x), X(y), X(x + w) - X(x), X(y + h) - X(y), rnds::Color::hex(rgb));
	}

	int HomeGrid::text(const std::string& t, bool medium, float size, float x, float y, uint32_t rgb, float maxW, int align,
		int maxLines, bool raw, float* width)
	{
		if (width) *width = 0;
		auto& f = medium ? fMed : fReg;
		if (t.empty() || !f) return 0;
		std::string key = std::to_string(medium) + "|" + std::to_string((int)size) + "|" + std::to_string((int)maxW) + "|" +
			std::to_string(maxLines) + (raw ? "r|" : "|") + t;
		auto it = texts.find(key);
		if (it == texts.end())
		{
			rnds::Verbatim v(raw);
			rnds::TextStyle st;
			st.font = f; st.size = size;
			std::u32string s = rnds::utf8to32(t);
			std::vector<rnds::TextLine> ls;
			if (maxLines != 1 && maxW > 0) ls = rnds::layoutWrap(s, st, (int)maxW, maxLines);
			else ls.push_back(maxW > 0 ? rnds::layoutEllipsis(s, st, (int)maxW) : rnds::layoutLine(s, st));
			std::vector<TextTex> made;
			for (auto& l : ls)
			{
				rnds::TextBitmap tb = rnds::renderLine(l, st, u, f->ascent(size));
				TextTex tt;
				if (!tb.bmp.empty()) tt.tex = be->upload(tb.bmp, true);
				tt.padX = tb.padX; tt.padY = tb.padY; tt.w = l.width;
				made.push_back(tt);
			}
			if (texts.size() > 400) texts.clear();
			it = texts.emplace(key, std::move(made)).first;
		}
		const float step = std::round(size * 1.12f);
		for (size_t i = 0; i < it->second.size(); i++)
		{
			const TextTex& tt = it->second[i];
			if (width) *width = std::max(*width, tt.w);
			if (!tt.tex) continue;
			float x0 = align == 1 ? x - tt.w / 2 : align == 2 ? x - tt.w : x;
			be->draw(tt.tex, std::floor(x0 * u) - tt.padX, std::floor((y + i * step) * u) - tt.padY, (float)tt.tex->w, (float)tt.tex->h, rnds::Color::hex(rgb));
		}
		return (int)it->second.size();
	}

	void HomeGrid::box(float x, float y, float w, float h, float radius, float border, uint32_t line, uint32_t bg, bool hollow, float shadow)
	{
		char key[96];
		snprintf(key, sizeof key, "%d,%d,%d,%d,%06x,%06x,%d,%d", (int)w, (int)h, (int)radius, (int)border, line, bg, hollow, (int)shadow);
		auto it = boxes.find(key);
		if (it == boxes.end())
		{
			rnds::BoxStyle st;
			st.radius = X(radius); st.border = X(border);
			st.borderColor = rnds::Color::hex(line);
			if (!hollow) st.bg = rnds::Color::hex(bg);
			if (shadow > 0) st.shadows.push_back({ X(shadow), X(shadow), 0, rnds::Color::hex(SHADOW), false });
			rnds::PaintedBox p = rnds::paintBox(st, (int)X(w), (int)X(h));
			rnds::Sprite sp;
			sp.tex = be->upload(p.bmp, false); sp.ox = p.originX; sp.oy = p.originY;
			if (boxes.size() > 120) boxes.clear();
			it = boxes.emplace(key, sp).first;
		}
		const rnds::Sprite& sp = it->second;
		if (sp.tex) be->draw(sp.tex, X(x) - sp.ox, X(y) - sp.oy, (float)sp.tex->w, (float)sp.tex->h, rnds::Color(1, 1, 1, 1));
	}

	// the open folder's panel. It changes size every frame as it opens and closes, and box() paints (and keeps) a
	// texture for each size, too slow at this size: four corners of one small box, and fills between them. In the
	// panel's own pixels: rounded piece by piece from the menu's units, the edges left seams on 640x480 and 1024x768
	void HomeGrid::panel(const Rect& q)
	{
		const float S = 36, R = X(S / 2), B = X(5), s = X(S);
		const float x0 = X(q.x), y0 = X(q.y), w = X(q.w), h = X(q.h), x1 = x0 + w, y1 = y0 + h;
		for (int i = 0; i < 4; i++)
		{
			const bool right = i & 1, low = i & 2;
			be->pushClip(right ? x1 - R : x0, low ? y1 - R : y0, R, R);
			box((right ? x1 - s : x0) / u, (low ? y1 - s : y0) / u, S, S, S / 2, 5, INK, PANEL, false, 0);
			be->popClip();
		}
		const rnds::Color ink = rnds::Color::hex(INK), bg = rnds::Color::hex(PANEL);
		be->fill(x0 + R, y0, w - R * 2, B, ink);
		be->fill(x0 + R, y1 - B, w - R * 2, B, ink);
		be->fill(x0, y0 + R, B, h - R * 2, ink);
		be->fill(x1 - B, y0 + R, B, h - R * 2, ink);
		be->fill(x0 + R, y0 + B, w - R * 2, R - B, bg);
		be->fill(x0 + R, y1 - R, w - R * 2, R - B, bg);
		be->fill(x0 + B, y0 + R, w - B * 2, h - R * 2, bg);
	}

	// the art in the middle of a box
	void HomeGrid::picture(const Item& it, const Rect& r, int zoom, bool whole)
	{
		const rnds::TexPtr* t = art(it, r.w, zoom, whole);
		if (!t || !*t) return;
		const float w = (float)(*t)->w, h = (float)(*t)->h;
		be->draw(*t, std::round(X(r.x) + (X(r.w) - w) / 2), std::round(X(r.y) + (X(r.h) - h) / 2), w, h, rnds::Color(1, 1, 1, 1));
	}

	void HomeGrid::button(const Rect& r, bool pressed, bool lit, bool focused)
	{
		const float d = pressed ? 4 : 0;
		box(r.x + d, r.y + d, r.w, r.h, 15, 5, lit ? banana() : INK, lit ? banana() : PLATE, false, pressed ? 0 : 5);
		if (focused) box(r.x - 9, r.y - 9, r.w + 18, r.h + 18, 21, 6, banana(), 0, true, 0);
	}

	void HomeGrid::tile(const Item& it, Rect r, bool pressed, bool lifted)
	{
		if (pressed) { r.x += 5; r.y += 5; }
		if (lifted) { r.x -= 8; r.y -= 10; }
		const float shadow = pressed ? 0 : lifted ? 14 : 6;
		if (it.kind == FOLDER || it.kind == DIR)
		{
			// a folder: its tab, then the body over the tab's foot
			box(r.x, r.y, std::round(r.w * 0.52f), 34, 12, 5, INK, blend(it.tint, INK, 0.25f), false, 0);
			r.y += 12; r.h -= 12;
		}
		box(r.x, r.y, r.w, r.h, 15, 5, INK, it.tint, false, shadow);
		Rect in = { r.x + 5, r.y + 5, r.w - 10, r.h - 10 };
		if (it.kind == DIR) { contents(it, in); return; }
		const bool plain = it.kind == GAME && it.art.empty() && it.rom.empty();
		if (!plain) { picture(it, in, size().zoom, false); return; }
		// a game without a picture: its system's icon and its name
		if (mSize == 0) text(it.title, false, 20, in.x + in.w / 2, in.y + 10, INK, in.w - 10, 1, 3, true);
		else
		{
			const float s = in.h - 62;
			picture(it, { in.x + (in.w - s) / 2, in.y + 6, s, s }, 1, false);
			text(it.title, false, 21, in.x + in.w / 2, in.y + in.h - 54, INK, in.w - 10, 1, 2, true);
		}
	}

	// the first four things in a folder of the owner's
	void HomeGrid::contents(const Item& it, const Rect& r)
	{
		const float g = std::round(r.w * 0.07f), s = std::floor((std::min(r.w, r.h) - g * 3) / 2);
		const float x0 = r.x + std::round((r.w - s * 2 - g) / 2), y0 = r.y + std::round((r.h - s * 2 - g) / 2);
		for (int k = 0; k < 4; k++)
		{
			Rect q = { x0 + (k % 2) * (s + g), y0 + (k / 2) * (s + g), s, s };
			if (k >= (int)it.inside.size()) { box(q.x, q.y, s, s, 10, 3, blend(it.tint, INK, 0.25f), 0, true, 0); continue; }
			const Item& in = tileItem(it.inside[k]);
			box(q.x, q.y, s, s, 10, 0, 0, in.tint, false, 0);
			picture(in, q, s > 130 ? 3 : 1, false);
		}
	}

	void HomeGrid::plus(const Rect& r, float s, uint32_t rgb)
	{
		const float t = std::round(s / 5), cx = r.x + std::round(r.w / 2), cy = r.y + std::round(r.h / 2);
		fill(cx - std::round(s / 2), cy - std::round(t / 2), s, t, rgb);
		fill(cx - std::round(t / 2), cy - std::round(s / 2), t, s, rgb);
	}

	void HomeGrid::backdrop(int screen)
	{
		float sx = 0, sw = W * u;
		be->screenSpan(screen, sx, sw);
		const int w = (int)std::lround(sw), h = (int)X(H);
		be->fill(sx, 0, sw, (float)h, rnds::Color::hex(BG));
		if (!dots[screen])
		{
			rnds::Bitmap b;
			b.w = w; b.h = h; b.alpha = true;
			b.px.assign((size_t)w * h, 0);
			const int gap = std::max(2, (int)X(12)), dot = std::max(1, (int)X(3));
			for (int y = 0; y < h; y++)
				for (int x = 0; x < w; x++)
					if (x % gap < dot && y % gap < dot) b.px[(size_t)y * w + x] = 9;
			dots[screen] = be->upload(b, false);
		}
		be->draw(dots[screen], sx, 0, (float)w, (float)h, rnds::Color(1, 1, 1, 1));
	}

	void HomeGrid::shutters(int screen)
	{
		if (mView != rnds::UI::LAUNCH) return;
		float t = 1;
		if (launchAt >= 0) t = motion() ? clamp01((now - launchAt - SHUT_FROM) / SHUT_MS) : 0;
		if (t <= 0) return;
		float sx = 0, sw = W * u;
		be->screenSpan(screen, sx, sw);
		const float h = std::round(X(H) / 2 * t * t);
		be->fill(sx, 0, sw, h, rnds::Color::hex(SHADOW));
		be->fill(sx, X(H) - h, sw, h, rnds::Color::hex(SHADOW));
	}

	void HomeGrid::drawTop()
	{
		float sx = 0, sw = W * u;
		be->screenSpan(0, sx, sw);
		const float L = sx / u, R = (sx + sw) / u;		// the panel's edges
		backdrop(0);
		// the status bar
		float w = 0;
		text("BANANA", true, 32, L + 28, 11, banana(), 0, 0, 1, true, &w);
		text("OS", true, 32, L + 28 + w + 2, 11, INK, 0, 0, 1, true);
		float x = R - 28;
		text(src->clockText(), true, 32, x, 11, INK, 0, 2, 1, true, &w);
		x -= w + 24;
		const float level = src->battery();
		const std::string mode = src->batteryMode();
		if (level >= 0 && !mode.empty())
		{
			x -= 50;
			fill(x, 19, 44, 24, INK); fill(x + 4, 23, 36, 16, BG); fill(x + 44, 26, 5, 10, INK);
			fill(x + 6, 25, std::max(3.0f, std::round(32 * std::min(1.0f, level))), 12, src->charging() ? banana() : level <= 0.15f ? 0xd9523f : INK);
			if (mode == "text") { x -= 10; text(std::to_string((int)std::lround(level * 100)) + "%", false, 28, x, 14, INK, 0, 2, 1, true, &w); x -= w; }
			x -= 24;
		}
		if (src->online()) { x -= 32; for (int i = 0; i < 4; i++) fill(x + i * 8, 37 - i * 6, 5, 6 + i * 6, INK); x -= 24; }
		text(src->dateText(), false, 28, x, 14, MUTED, 0, 2, 1, true);

		const Item* it = chosen();
		const uint32_t tint = it ? it->tint : PLATE;
		fill(L, 60, R - L, 540, tint);
		fill(L, 60, R - L, 4, INK); fill(L, 596, R - L, 4, INK);
		if (it)
		{
			// the chosen one's picture drops onto its plate, its name comes in beside it
			const float p = motion() ? ease(clamp01((now - bannerAt) / BANNER_MS)) : 1;
			const float up = std::round((1 - p) * 22), in = std::round((1 - p) * 36);
			Rect pl = { L + 126, 150 - up, 360, 360 };
			if (it->kind == FOLDER || it->kind == DIR)
			{
				box(pl.x, pl.y - 26, 190, 70, 18, 6, INK, blend(tint, INK, 0.25f), false, 0);
			}
			box(pl.x, pl.y, pl.w, pl.h, 21, 6, INK, blend(tint, BG, 0.55f), false, 12);
			const Rect in0 = { pl.x + 14, pl.y + 14, pl.w - 28, pl.h - 28 };
			if (it->kind == DIR) contents(*it, in0);
			else if (it->kind == BLANK) plus(in0, 120, MUTED);
			else picture(*it, in0, 5, true);
			const float tx = L + 558 + in, tw = R - 60 - (L + 558);
			const bool raw = it->kind == GAME || it->kind == DIR;
			text(it->eyebrow, false, 32, tx, 164, blend(tint, INK, 0.72f), tw);
			int lines = text(it->title, true, 66, tx, 208, INK, tw, 0, 2, raw);
			float y = 208 + lines * 74 + 22;
			fill(tx, y, tw, 4, blend(tint, INK, 0.45f));
			y += 24;
			if (it->kind == FOLDER && it->resume) { text("Last played", false, 28, tx, y, blend(tint, INK, 0.72f), tw); y += 36; }
			text(it->line, false, 32, tx, y, INK, tw, 0, 1, it->kind == FOLDER);
			if (it->fav) { y += it->line.empty() ? 0 : 44; text("Favorite", false, 28, tx, y, banana(), tw); }
			// what is known about it
			for (int i = 0; i < 3; i++)
			{
				if (it->stat[i].empty()) continue;
				const float cx = L + 126 + i * 330;
				text(it->stat[i], true, 40, cx, 612, INK, 310);
				text(it->statLabel[i], false, 26, cx, 662, MUTED, 310);
			}
		}
		else
		{
			text(src->emptyTitle(), true, 66, (L + R) / 2, 250, INK, R - L - 120, 1);
			text(src->emptyHint(), false, 32, (L + R) / 2, 350, INK, R - L - 120, 1, 2);
		}
		shutters(0);
	}

	HomeGrid::Rect HomeGrid::heldAt() const
	{
		const float t = size().tile;
		Rect r = { selX - std::round(pageF[mBoard] * W), selY, t, t };
		if (mFinger) { r.x = fx - t / 2; r.y = fy - t / 2; }
		else if (overFolder()) r.y -= std::round(t * 0.3f);	// (the folder it would go in stays in sight)
		return r;
	}

	// the held tile would go into the folder under it
	bool HomeGrid::overFolder() const
	{
		const int i = mHeld >= 0 && mBoard == ON_HOME && tiles[mHeld].shelf >= 0 ? itemAt(homeSlot) : -1;
		return i >= 0 && tiles[i].kind == DIR;
	}

	void HomeGrid::grid(Board board)
	{
		const Board was = mBoard;
		mBoard = board;	// (the slots of what is drawn)
		const int n = per(), count = pages();
		const float pf = pageF[board];
		const bool active = was == board, home = board == ON_HOME;
		be->pushClip(X(home ? 0 : 18), X(GY - 8), X(home ? W : W - 36), X(GH + 16));
		for (int p = std::max(0, (int)std::floor(pf)); p <= (int)std::ceil(pf) && p < count; p++)
			for (int i = 0; i < n; i++)
			{
				const int slot = p * n + i;
				Rect r = tileAt(slot);
				r.x += std::round((p - pf) * W);
				int at = itemAt(slot);
				const bool pressed = active && ((mDown && mPress.spot == TILE && mPress.n == slot) ||
					(launchAt >= 0 && slot == cursor()));
				if (at < 0)
				{
					if (!home && mHeld < 0) continue;
					box(r.x + 6, r.y + 6, r.w - 12, r.h - 12, 15, 3, EMPTY, 0, true, 0);
					if (active && mHeld < 0 && mBar < 0 && slot == cursor() && usable(slot)) plus(r, 40, pressed ? INK : MUTED);
					continue;
				}
				Item& it = board == ON_GAMES ? gameItem(at) : tileItem(at);
				bool moving = false;
				if (board != ON_GAMES) for (auto& g : glides) moving = moving || g.id == it.id;
				if (!moving) tile(it, r, pressed, false);
				if (mSize == 2) text(it.title, false, 26, r.x + r.w / 2, r.y + r.h + 14, INK, r.w + 16, 1, 1, it.kind != FOLDER);
			}
		if (active && mBar < 0 && usable(cursor()))
			box(selX - std::round(pf * W) - 11, selY - 11, size().tile + 22, size().tile + 22, 23, 8, banana(), 0, true, 0);
		// tiles on their way to where they were put
		if (active && board != ON_GAMES)
			for (auto& g : glides)
			{
				const int i = find(g.id), c = cursor();
				if (i < 0 || i == mHeld) continue;
				int slot = -1;
				for (int k = std::max(0, c / n - 1) * n; k < (c / n + 2) * n && slot < 0; k++) if (itemAt(k) == i) slot = k;
				if (slot < 0) continue;
				const float t = ease(clamp01((now - glideAt) / GLIDE_MS));
				Rect r = tileAt(slot);
				r.x += slot / n * W;
				r.x = std::round(g.x + (r.x - g.x) * t - pf * W); r.y = std::round(g.y + (r.y - g.y) * t);
				tile(tileItem(i), r, false, false);
			}
		be->popClip();
		if (count > 1 && count <= 24)
		{
			const int page = std::min(count - 1, std::max(0, (int)std::lround(pf)));
			for (int i = 0; i < count; i++) fill(W / 2 - count * 15 + 6 + i * 30, MARK_Y, 18, 7, i == page ? banana() : MARK_OFF);
		}
		mBoard = was;
	}

	void HomeGrid::drawBottom()
	{
		backdrop(1);
		const float p = folderP();
		const bool shown = mBoard != ON_HOME && p >= 1;
		auto down = [&](Spot s, int n = 0) { return mDown && mPress == Hit{ s, n }; };

		if (!shown)
		{
			for (int i = 0; i < BAR_N; i++)
			{
				Rect r = { GX + i * 96, BAR_Y, BAR_W, BAR_H };
				button(r, down(BAR, i), false, mBar == i);
				const float d = down(BAR, i) ? 4 : 0, cx = r.x + d + 39, cy = r.y + d + 33;
				if (i == 0)
				{
					// a gear: teeth, body, hole
					fill(cx - 5, cy - 20, 10, 40, INK); fill(cx - 20, cy - 5, 40, 10, INK);
					fill(cx - 15, cy - 15, 30, 30, INK); fill(cx - 5, cy - 5, 10, 10, PLATE);
				}
				else
				{
					// a magnifying glass
					fill(cx - 14, cy - 18, 20, 5, INK); fill(cx - 14, cy + 2, 20, 5, INK);
					fill(cx - 19, cy - 13, 5, 15, INK); fill(cx + 6, cy - 13, 5, 15, INK);
					for (int k = 0; k < 3; k++) fill(cx + 6 + k * 5, cy + 2 + k * 5, 6, 6, INK);
				}
			}
			grid(ON_HOME);
		}
		const bool taking = shown && mBoard == ON_DIR && mHeld >= 0;	// a tile of the open folder is held
		if (taking)
		{
			// where to let go of it to take it out
			Rect c = { GX, BAR_Y, GW, BAR_H };
			const bool pr = down(CLOSE), lit = mFinger && outside();
			button(c, pr, lit, false);
			const float d = pr ? 4 : 0;
			const uint32_t ink = lit ? rnds::inkOn(banana()) & 0xffffff : INK;
			// an arrow up out of a tray
			const float ax = c.x + d + 214, ay = c.y + d + 12;
			fill(ax + 15, ay, 8, 26, ink); fill(ax + 9, ay + 5, 20, 5, ink); fill(ax + 4, ay + 10, 30, 5, ink);
			fill(ax, ay + 24, 5, 17, ink); fill(ax + 33, ay + 24, 5, 17, ink); fill(ax, ay + 36, 38, 5, ink);
			text("X", true, 34, ax + 60, c.y + d + 13, lit ? ink : banana(), 0, 0, 1, true);
			text("Take out of this folder", true, 32, ax + 96, c.y + d + 14, ink, 520);
		}
		else if (shown)
		{
			Rect c = { GX, BAR_Y, 190, BAR_H };
			button(c, down(CLOSE), false, false);
			const float d = down(CLOSE) ? 4 : 0;
			text("B", true, 34, c.x + d + 24, c.y + d + 13, banana(), 0, 0, 1, true);
			text("Close", false, 32, c.x + d + 60, c.y + d + 14, INK, 118);
			const bool own = mBoard == ON_DIR;
			if (own) text(dirs[mDir].name, true, 40, 478, 22, INK, 500, 1, 1, true);
			else if (nSys) text(tiles[mSys].title, true, 40, 478, 22, INK, 500, 1);
		}
		if (p > 0 || mBoard != ON_HOME)
		{
			Rect q = { 12, GY - 8, W - 24, GH + 16 };
			if (!shown)
			{
				Rect r = tileAt(folderSlot);
				auto at = [&](float a, float b) { return std::round(a + (b - a) * p); };
				q = { at(r.x, q.x), at(r.y, q.y), at(r.w, q.w), at(r.h, q.h) };
			}
			panel(q);
			// closing: the folder's tile rides back in the panel, or the panel would cover its icon until the end
			const int closing = !shown && mBoard == ON_HOME ? itemAt(folderSlot) : -1;
			if (closing >= 0)
			{
				const float s = size().tile;
				tile(tileItem(closing), { q.x + std::round((q.w - s) / 2), q.y + std::round((q.h - s) / 2), s, s }, false, false);
			}
			// Reveal the contents inside the growing panel, clear of its corners. Drawing them from the first
			// frame also queues their pictures instead of waiting until the opening animation ends.
			if (!shown) be->pushClip(X(q.x + 18), X(q.y + 18), X(q.w - 36), X(q.h - 36));
			const bool own = mBoard == ON_DIR;
			if (own && mHeld < 0 && std::all_of(dirs[mDir].at.begin(), dirs[mDir].at.end(), [](int i) { return i < 0; }))
			{
				text("Nothing in here yet", true, 44, W / 2, 280, INK, 800, 1);
				text("Hold a game or an app on the home menu, then drop it on this folder.", false, 28, W / 2, 344, MUTED, 700, 1, 2);
			}
			else if (own) grid(ON_DIR);
			else if (mBoard == ON_GAMES && games.empty())
			{
				text(src->emptyTitle(), true, 44, W / 2, 280, INK, 800, 1);
				text(src->emptyHint(), false, 28, W / 2, 344, MUTED, 800, 1, 2);
			}
			else if (mBoard == ON_GAMES) grid(ON_GAMES);
			if (!shown) be->popClip();
		}

		if (mHeld >= 0) tile(tileItem(mHeld), heldAt(), false, true);	// (over the folder it was lifted out of, too)

		// the tiles' size
		for (int i = 0; i < 2 && !taking; i++)
		{
			const bool can = i ? mSize < 2 : mSize > 0, pr = can && down(i ? LARGER : SMALLER);
			Rect r = { i ? 858.0f : 762.0f, BAR_Y, BAR_W, BAR_H };
			button(r, pr, false, false);
			const float d = pr ? 4 : 0;
			const uint32_t c = can ? INK : MARK_OFF;
			fill(r.x + d + 25, r.y + d + 30, 28, 6, c);
			if (i) fill(r.x + d + 36, r.y + d + 19, 6, 28, c);
		}

		// what the buttons do now, each one a button to tap
		const Item* it = chosen();
		const bool held = mHeld >= 0, menu = !mMenu.empty(), wide = menu || held;
		const char* what[3] = { "", "", "" };
		if (menu) { what[1] = "Back"; what[2] = "Choose"; }
		else if (held) { what[1] = "Put back"; what[2] = overFolder() ? "Put in folder" : "Place here"; }
		else if (mBoard == ON_GAMES && it) { what[0] = inApps() ? "" : "Options"; what[1] = "Add"; what[2] = inApps() ? "Open" : "Start"; }
		else if (it && it->kind == BLANK) what[2] = "New folder";
		else if (it && (mBoard == ON_HOME || itemAt(dirSlot) >= 0))
		{
			what[0] = it->shelf >= 0 || it->kind == DIR ? "Options" : it->resume ? "Last played" : "";
			what[1] = "Move";
			what[2] = it->kind == GAME ? "Start" : "Open";
		}
		const float fxs[3] = { GX, wide ? GX : 288, 498 }, fws[3] = { 246, wide ? 456.0f : 192.0f, 438 };
		const char* keys[3] = { "X", held || menu ? "B" : "Y", "A" };
		const Spot spots[3] = { CHIP_X, CHIP_Y, CHIP_A };
		for (int i = 0; i < 3; i++)
		{
			const bool pr = *what[i] && down(spots[i]), lit = i == 2 && *what[i];
			Rect r = { fxs[i], FOOT_Y, fws[i], FOOT_H };
			if (!*what[i]) continue;
			button(r, pr, lit, false);
			const float d = pr ? 4 : 0;
			const uint32_t ink = lit ? rnds::inkOn(banana()) & 0xffffff : INK;
			const float tx = lit ? r.x + r.w / 2 - 54 : r.x + 20;
			text(keys[i], true, 34, tx + d, r.y + d + 11, lit ? ink : banana(), 0, 0, 1, true);
			const bool list = i == 0 && !std::strcmp(what[0], "Options");	// (it opens a list: three lines say so)
			for (int k = 0; list && k < 3; k++) { fill(r.x + d + 188, r.y + d + 19 + k * 10, 6, 5, INK); fill(r.x + d + 199, r.y + d + 19 + k * 10, 24, 5, INK); }
			text(what[i], lit, 30, tx + d + 36, r.y + d + 13, ink, lit ? r.w / 2 : r.w - (list ? 120 : 68));
		}
		if (menu)
		{
			const Rect m = menuAt();
			box(m.x, m.y, m.w, m.h, 18, 5, INK, PANEL, false, 12);
			if (it) text(it->title, true, 34, m.x + m.w / 2, m.y + 18, INK, m.w - 60, 1, 1, it->kind != FOLDER);
			for (int i = 0; i < (int)mMenu.size(); i++)
			{
				const Rect r = rowAt(i);
				const bool on = i == mMenuAt, pr = down(ROW, i);
				const float d = pr ? 4 : 0;
				button(r, pr, on, false);
				text(mMenu[i].label, on, 30, r.x + d + 24, r.y + d + 15, on ? rnds::inkOn(banana()) & 0xffffff : INK, r.w - 48);
			}
		}
		shutters(1);
	}

	void HomeGrid::render()
	{
		be->beginScreen(0); drawTop(); be->endScreen();
		be->beginScreen(1); drawBottom(); be->endScreen();
		mMidway = moving();
	}
}
