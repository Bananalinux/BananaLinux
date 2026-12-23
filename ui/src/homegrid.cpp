#include "homegrid.h"
#include <algorithm>
#include <cstdio>
#include <fstream>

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
		const double HOLD = 450, EDGE = 550, FOLDER_MS = 180, BANNER_MS = 180;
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

	HomeGrid::HomeGrid(rnds::Source* src, rnds::Backend* be, const std::string& fontDir, const std::string& orderFile, float scale)
		: src(src), be(be), orderFile(orderFile), u(scale / 1.5f)
	{
		fReg = rnds::Font::load(fontDir + "/PixelifySans-Regular.ttf");
		fMed = rnds::Font::load(fontDir + "/PixelifySans-Medium.ttf");
		std::ifstream f(orderFile);
		std::string line;
		while (std::getline(f, line))
		{
			size_t sp = line.find(' ');
			if (sp == std::string::npos) continue;
			std::string name = line.substr(sp + 1);
			int n = atoi(line.c_str());
			if (name == "size") mSize = std::min(2, std::max(0, n));
			else if (n >= 0 && n < 1000) places[name] = n;
		}
		rebuild();
	}

	// ---- what is shown -----------------------------------------------------------------------------------------------
	const HomeGrid::Size& HomeGrid::size() const
	{
		static const Size sizes[3] = { { 7, 4, 104, 1 }, { 5, 3, 144, 2 }, { 4, 2, 204, 2 } };
		return sizes[mSize];
	}

	void HomeGrid::rebuild()
	{
		systems.clear();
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
			systems.push_back(it);
		}
		mSys = std::min(std::max(0, mSys), std::max(0, (int)systems.size() - 1));
		games.assign(src->gameCount(), Item());
		mGame = std::min(std::max(0, mGame), std::max(0, (int)games.size() - 1));
		place();
	}

	// every tile in the slot it was left in; one never placed, or whose slot is taken, in the first free slot
	void HomeGrid::place()
	{
		home.clear();
		std::vector<int> rest;
		auto put = [&](int slot, int i) { if (slot >= (int)home.size()) home.resize(slot + 1, -1); home[slot] = i; };
		for (int i = 0; i < (int)systems.size(); i++)
		{
			auto p = places.find(systems[i].id);
			if (p != places.end() && (p->second >= (int)home.size() || home[p->second] < 0)) put(p->second, i);
			else rest.push_back(i);
		}
		int slot = 0;
		for (int i : rest) { while (slot < (int)home.size() && home[slot] >= 0) slot++; put(slot, i); }
		auto at = std::find(home.begin(), home.end(), mSys);
		homeSlot = at == home.end() ? 0 : (int)(at - home.begin());
	}

	void HomeGrid::save()
	{
		for (int i = 0; i < (int)home.size(); i++) if (home[i] >= 0) places[systems[home[i]].id] = i;
		std::string tmp = orderFile + ".tmp";
		{
			std::ofstream f(tmp);
			f << mSize << " size\n";
			for (auto& p : places) f << p.second << ' ' << p.first << '\n';
			f.flush();
			if (!f) { if (mLog) mLog("home grid: can't write " + tmp); std::remove(tmp.c_str()); return; }
		}
		if (std::rename(tmp.c_str(), orderFile.c_str()) && mLog) mLog("home grid: can't write " + orderFile);
	}

	HomeGrid::Item& HomeGrid::gameItem(int i)
	{
		Item& it = games[i];
		if (it.made) return it;
		rnds::GameInfo g = src->game(i);
		it.made = true;
		it.kind = inApps() ? APP : GAME;
		it.title = g.title;
		it.eyebrow = g.sub;
		it.rom = g.rom;
		it.art = !g.box.empty() ? g.box : !g.label.empty() ? g.label : g.cart;
		it.icon = g.icon;
		it.tint = blend(BG, rgbOf(g.accent), 0.36f);
		if (it.kind == APP) { it.eyebrow = systems[mSys].title; it.art.clear(); return it; }
		it.fav = g.fav;
		it.line = g.achLabel;
		it.stat[0] = g.plays; it.statLabel[0] = "Times played";
		it.stat[1] = g.last; it.statLabel[1] = "Last played";
		it.stat[2] = g.time; it.statLabel[2] = "Play time";
		return it;
	}

	int HomeGrid::itemAt(int slot) const
	{
		if (slot < 0) return -1;
		if (mFolder) return slot < (int)games.size() ? slot : -1;
		return slot < (int)home.size() ? home[slot] : -1;
	}

	const HomeGrid::Item* HomeGrid::chosen()
	{
		if (mFolder) return games.empty() ? nullptr : &gameItem(mGame);
		return systems.empty() ? nullptr : &systems[mSys];
	}

	int HomeGrid::pages() const
	{
		int n = (int)games.size();
		if (!mFolder)
		{
			n = (int)home.size();
			while (n > 0 && home[n - 1] < 0) n--;
			if (mHeld >= 0) return std::max(homeSlot / per() + 1, (n + per() - 1) / per() + 1);	// (an empty page to start)
		}
		return std::max(1, (n + per() - 1) / per());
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
		if (mFolder)
		{
			if (i < 0) return;
			if (i != mGame) bannerAt = now;
			mGame = i;
			src->selectGame(i);
			return;
		}
		homeSlot = slot;
		if (mHeld >= 0 || i < 0) return;	// (a held tile stays the chosen one)
		if (i != mSys) bannerAt = now;
		mSys = i;
		src->selectSystem(i);
	}

	void HomeGrid::snap()
	{
		const int c = cursor(), p = c / per();
		Rect r = tileAt(c);
		pageF[mFolder] = (float)p;
		selX = r.x + p * W; selY = r.y;
	}

	bool HomeGrid::step(int dx, int dy)
	{
		const int c = cursor(), n = per(), cols = size().cols, rows = size().rows;
		const int page = c / n, row = c % n / cols, col = c % cols;
		auto usable = [&](int slot) { return mHeld >= 0 || itemAt(slot) >= 0; };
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
			if (dy < 0 && mHeld < 0 && !mFolder) { mBar = col * BAR_N / cols; return true; }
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
				if (d < d0 && (mHeld >= 0 || itemAt(p * n + i) >= 0)) { d0 = d; best = p * n + i; }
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
		save();
		snap();
	}

	void HomeGrid::setHome(int sys)
	{
		mSys = std::min(std::max(0, sys), std::max(0, (int)systems.size() - 1));
		mView = rnds::UI::HOME;
		mFolder = false;
		mHeld = mBar = -1;
		folderAt = -1e9; folderOpening = false;
		launchAt = -1;
		auto at = std::find(home.begin(), home.end(), mSys);
		homeSlot = at == home.end() ? 0 : (int)(at - home.begin());
		if (!systems.empty()) src->selectSystem(mSys);
		snap();
	}

	void HomeGrid::setLibrary(int sys, int game)
	{
		setHome(sys);
		mView = rnds::UI::LIBRARY;
		mFolder = folderOpening = true;
		games.assign(src->gameCount(), Item());
		mGame = std::min(std::max(0, game), std::max(0, (int)games.size() - 1));
		if (!games.empty()) src->selectGame(mGame);
		snap();
	}

	void HomeGrid::dataChanged()
	{
		mHeld = mBar = -1;
		mFinger = mDown = false;
		rebuild();
		snap();
	}

	// the chosen tile opened: a folder's games, or the app itself
	bool HomeGrid::open()
	{
		if (mFolder)
		{
			if (games.empty() || inApps()) return false;
			startLaunch(mGame);
			return true;
		}
		if (systems.empty()) return false;
		const bool app = systems[mSys].kind == APP;
		int g = src->openLibrary(mSys);
		if (app) { startLaunch(g); return true; }
		mFolder = true;
		mView = rnds::UI::LIBRARY;
		games.assign(src->gameCount(), Item());
		mGame = std::min(std::max(0, g), std::max(0, (int)games.size() - 1));
		folderAt = bannerAt = now; folderOpening = true;
		snap();
		return true;
	}

	void HomeGrid::close()
	{
		mFolder = false;
		mView = rnds::UI::HOME;
		src->backToHome();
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

	void HomeGrid::pickUp(bool finger)
	{
		if (mFolder || mView != rnds::UI::HOME || itemAt(homeSlot) < 0) return;
		mHeld = homeSlot;
		mFinger = finger;
		edgeAt = -1;
	}

	// the held tile put down where the cursor is (what was there goes to where it came from), or back
	void HomeGrid::drop(bool keep)
	{
		if (mHeld < 0) return;
		const int from = mHeld, to = homeSlot;
		mHeld = -1;
		mFinger = false;
		if (keep && to != from)
		{
			if (to >= (int)home.size()) home.resize(to + 1, -1);
			std::swap(home[from], home[to]);
			save();
		}
		else homeSlot = from;
	}

	bool HomeGrid::press(Button b)
	{
		using UI = rnds::UI;
		if (mView == UI::LAUNCH) return false;
		mDown = false;
		const int dx = b == UI::LEFT ? -1 : b == UI::RIGHT ? 1 : 0, dy = b == UI::UP ? -1 : b == UI::DOWN ? 1 : 0;
		if (mBar >= 0)
		{
			if (dx) { int to = mBar + dx; if (to < 0 || to >= BAR_N) return false; mBar = to; return true; }
			if (b == UI::A) { activate({ BAR, mBar }); return true; }
			if (b == UI::DOWN || b == UI::B) { mBar = -1; return true; }
			return false;
		}
		if (dx || dy) return step(dx, dy);
		if (b == UI::L) return turn(-1);
		if (b == UI::R) return turn(1);
		if (mHeld >= 0)
		{
			if (b == UI::A || b == UI::Y) { drop(true); return true; }
			if (b == UI::B) { drop(false); return true; }
			return false;
		}
		if (b == UI::A) return open();
		if (b == UI::B) { if (!mFolder) return false; close(); return true; }
		if (b == UI::Y)
		{
			if (!mFolder) { pickUp(false); return mHeld >= 0; }
			if (games.empty() || inApps()) return false;
			src->toggleGameFav(mGame);
			games[mGame].made = false;
			return true;
		}
		if (b == UI::X && !mFolder && !systems.empty() && systems[mSys].resume)
		{
			int g = src->resumeGame(mSys);
			if (g < 0) return false;
			mFolder = folderOpening = true;
			folderAt = -1e9;
			games.assign(src->gameCount(), Item());
			mGame = std::min(g, std::max(0, (int)games.size() - 1));
			snap();
			startLaunch(g);
			return true;
		}
		return false;
	}

	// ---- touch -------------------------------------------------------------------------------------------------------
	HomeGrid::Hit HomeGrid::hit(float x, float y) const
	{
		if (y < GY - 4)
		{
			if (Rect{ 744, 0, 96, GY }.has(x, y)) return { SMALLER, 0 };
			if (Rect{ 840, 0, 120, GY }.has(x, y)) return { LARGER, 0 };
			if (mFolder) return x < 230 ? Hit{ CLOSE, 0 } : Hit();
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
		case CLOSE: close(); return true;
		case CHIP_X: if (mFolder) { if (games.empty() || inApps()) return false; mTapKey = "x"; return true; } return press(rnds::UI::X);
		case CHIP_Y: return press(mHeld >= 0 ? rnds::UI::B : rnds::UI::Y);	// (Put back, while a tile is held)
		// (the host opens its own pages' tiles, and the Apps folder's, on A)
		case CHIP_A: if (mHeld >= 0) return press(rnds::UI::A); mTapKey = "a"; return true;
		case TILE:
			if (mHeld >= 0) { homeSlot = h.n; drop(true); return true; }
			if (itemAt(h.n) < 0) return false;
			if (h.n != cursor()) { select(h.n); return true; }
			mTapKey = "a";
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
			downX = fx = x; downY = fy = y; downAt = now;
			downPage = pageF[mFolder];
			mPress = hit(x, y);
			return true;
		}
		if (!mDown) return false;
		mDown = false;
		if (mFinger) { drop(true); return true; }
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
			Hit h = hit(x, y);
			if (h.spot == TILE) homeSlot = h.n;
			const bool edge = x < 36 || x > W - 36;
			if (!edge) edgeAt = -1; else if (edgeAt < 0) edgeAt = now;
			return true;
		}
		if (!mDrag && std::fabs(x - downX) > 16 && downY >= GY && downY < MARK_Y && mHeld < 0) { mDrag = true; mPress = Hit(); }
		if (mDrag)
		{
			float p = downPage - (x - downX) / W, end = (float)(pages() - 1);
			if (p < 0) p *= 0.3f; else if (p > end) p = end + (p - end) * 0.3f;	// (nothing further: it gives a little)
			pageF[mFolder] = p;
			return true;
		}
		if (mPress.spot != NOWHERE && !(hit(x, y) == mPress)) { mPress = Hit(); return true; }
		return false;
	}

	void HomeGrid::touchCancel()
	{
		mDown = mDrag = false;
		mPress = Hit();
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

		if (mDown && !mDrag && !mFinger && mHeld < 0 && mPress.spot == TILE && !mFolder && now - downAt >= HOLD && itemAt(mPress.n) >= 0)
		{
			select(mPress.n);
			mPress = Hit();
			pickUp(true);
		}
		if (mFinger && edgeAt >= 0 && now - edgeAt >= EDGE) { turn(fx < W / 2 ? -1 : 1); edgeAt = now; }

		const int c = cursor(), p = c / per();
		Rect r = tileAt(c);
		auto towards = [&](float& v, float to, double tau, float near)
		{
			v = motion() ? v + (to - v) * (float)(1 - std::exp(-dt / tau)) : to;
			if (std::fabs(to - v) < near) v = to;
		};
		if (!mDrag) towards(pageF[mFolder], (float)p, 55, 0.001f);
		towards(selX, r.x + p * W, 32, 0.6f);
		towards(selY, r.y, 32, 0.6f);

		if (launchAt >= 0)
		{
			const double e = now - launchAt;
			if (!cued && e >= SHUT_FROM) { cued = true; src->cue("insert"); }
			if (e >= (motion() ? LAUNCH_MS : SHUT_FROM)) { launchAt = -1; src->launch(launchGame); }
		}
	}

	bool HomeGrid::animating() const
	{
		if (launchAt >= 0) return true;
		const int c = cursor(), p = c / per();
		Rect r = tileAt(c);
		if ((!mDrag && pageF[mFolder] != p) || selX != r.x + p * W || selY != r.y) return true;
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
		if (mDown && !mDrag && mHeld < 0 && !mFolder && mPress.spot == TILE && itemAt(mPress.n) >= 0) return std::max(1, (int)std::ceil(downAt + HOLD - now));
		return -1;
	}

	void HomeGrid::trim()
	{
		arts.clear(); artOrder.clear(); texts.clear(); boxes.clear();
	}

	// ---- pictures: the worker fits them ------------------------------------------------------------------------------
	bool HomeGrid::workOnce()
	{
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
		if (it.kind == FOLDER)
		{
			// a folder: its tab, then the body over the tab's foot
			box(r.x, r.y, std::round(r.w * 0.52f), 34, 12, 5, INK, blend(it.tint, INK, 0.25f), false, 0);
			r.y += 12; r.h -= 12;
		}
		box(r.x, r.y, r.w, r.h, 15, 5, INK, it.tint, false, shadow);
		Rect in = { r.x + 5, r.y + 5, r.w - 10, r.h - 10 };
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
			if (it->kind == FOLDER)
			{
				box(pl.x, pl.y - 26, 190, 70, 18, 6, INK, blend(tint, INK, 0.25f), false, 0);
			}
			box(pl.x, pl.y, pl.w, pl.h, 21, 6, INK, blend(tint, BG, 0.55f), false, 12);
			picture(*it, { pl.x + 14, pl.y + 14, pl.w - 28, pl.h - 28 }, 5, true);
			const float tx = L + 558 + in, tw = R - 60 - (L + 558);
			const bool raw = it->kind == GAME;
			text(it->eyebrow, false, 32, tx, 164, blend(tint, INK, 0.72f), tw);
			int lines = text(it->title, true, 66, tx, 208, INK, tw, 0, 2, raw);
			float y = 208 + lines * 74 + 22;
			fill(tx, y, tw, 4, blend(tint, INK, 0.45f));
			y += 24;
			if (it->kind == FOLDER && it->resume) { text("Last played", false, 28, tx, y, blend(tint, INK, 0.72f), tw); y += 36; }
			text(it->line, false, 32, tx, y, INK, tw, 0, 1, it->kind == FOLDER);
			if (it->fav) { y += it->line.empty() ? 0 : 44; text("Favourite", false, 28, tx, y, banana(), tw); }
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

	void HomeGrid::grid(bool folder)
	{
		const bool was = mFolder;
		mFolder = folder;	// (the slots of what is drawn)
		const int n = per(), count = pages();
		const float pf = pageF[folder];
		const bool active = was == folder;
		be->pushClip(X(folder ? 18 : 0), X(GY - 8), X(folder ? W - 36 : W), X(GH + 16));
		for (int p = std::max(0, (int)std::floor(pf)); p <= (int)std::ceil(pf) && p < count; p++)
			for (int i = 0; i < n; i++)
			{
				const int slot = p * n + i;
				Rect r = tileAt(slot);
				r.x += std::round((p - pf) * W);
				int at = itemAt(slot);
				if (at < 0 || slot == mHeld)
				{
					if (!folder) box(r.x + 6, r.y + 6, r.w - 12, r.h - 12, 15, 3, EMPTY, 0, true, 0);
					continue;
				}
				Item& it = folder ? gameItem(at) : systems[at];
				const bool pressed = active && ((mDown && mPress.spot == TILE && mPress.n == slot) ||
					(launchAt >= 0 && slot == cursor()));
				tile(it, r, pressed, false);
				if (mSize == 2) text(it.title, false, 26, r.x + r.w / 2, r.y + r.h + 14, INK, r.w + 16, 1, 1, folder);
			}
		if (active && mBar < 0 && itemAt(cursor()) + (mHeld >= 0) >= 0)
			box(selX - std::round(pf * W) - 11, selY - 11, size().tile + 22, size().tile + 22, 23, 8, banana(), 0, true, 0);
		if (active && mHeld >= 0 && mHeld < (int)home.size() && home[mHeld] >= 0)
		{
			Rect r = { selX - std::round(pf * W), selY, size().tile, size().tile };
			if (mFinger) { r.x = fx - r.w / 2; r.y = fy - r.h / 2; }
			tile(systems[home[mHeld]], r, false, true);
		}
		be->popClip();
		if (count > 1 && count <= 24)
		{
			const int page = std::min(count - 1, std::max(0, (int)std::lround(pf)));
			for (int i = 0; i < count; i++) fill(W / 2 - count * 15 + 6 + i * 30, MARK_Y, 18, 7, i == page ? banana() : MARK_OFF);
		}
		mFolder = was;
	}

	void HomeGrid::drawBottom()
	{
		backdrop(1);
		const float p = folderP();
		const bool shown = mFolder && p >= 1;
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
			grid(false);
		}
		if (p > 0 && !shown)
		{
			// the folder opening out of its tile, or closing into it
			Rect r = tileAt(homeSlot);
			auto at = [&](float a, float b) { return std::round(a + (b - a) * p); };
			Rect q = { at(r.x, 12), at(r.y, GY - 8), at(r.w, W - 24), at(r.h, GH + 16) };
			fill(q.x, q.y, q.w, q.h, INK);
			fill(q.x + 5, q.y + 5, q.w - 10, q.h - 10, PANEL);
		}
		if (shown)
		{
			Rect c = { GX, BAR_Y, 190, BAR_H };
			button(c, down(CLOSE), false, false);
			const float d = down(CLOSE) ? 4 : 0;
			text("B", true, 34, c.x + d + 24, c.y + d + 13, banana(), 0, 0, 1, true);
			text("Close", false, 32, c.x + d + 60, c.y + d + 14, INK, 118);
			if (!systems.empty()) text(systems[mSys].title, true, 40, 478, 22, INK, 500, 1);
			box(12, GY - 8, W - 24, GH + 16, 18, 5, INK, PANEL, false, 0);
			if (games.empty())
			{
				text(src->emptyTitle(), true, 44, W / 2, 280, INK, 800, 1);
				text(src->emptyHint(), false, 28, W / 2, 344, MUTED, 800, 1, 2);
			}
			else grid(true);
		}

		// the tiles' size
		for (int i = 0; i < 2; i++)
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
		const bool held = mHeld >= 0;
		const char* what[3] = { "", "", "" };
		if (held) { what[1] = "Put back"; what[2] = "Place here"; }
		else if (mFolder && it && inApps()) what[2] = "Open";
		else if (mFolder && it) { what[0] = "Options"; what[1] = it->fav ? "Unstar" : "Star"; what[2] = "Start"; }
		else if (it) { what[0] = it->resume ? "Last played" : ""; what[1] = "Move"; what[2] = "Open"; }
		const float fxs[3] = { GX, held ? GX : 288, 498 }, fws[3] = { 246, held ? 456.0f : 192.0f, 438 };
		const char* keys[3] = { "X", held ? "B" : "Y", "A" };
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
			text(what[i], lit, 30, tx + d + 36, r.y + d + 13, ink, lit ? r.w / 2 : r.w - 68);
		}
		shutters(1);
	}

	void HomeGrid::render()
	{
		be->beginScreen(0); drawTop(); be->endScreen();
		be->beginScreen(1); drawBottom(); be->endScreen();
	}
}
