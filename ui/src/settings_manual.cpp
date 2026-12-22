// banana-ui: a game's manual on both panels, opened from the game's page (X on the game): a PDF, or a folder of its
// pages as pictures. A page is as wide as the panels and runs from the top one on to the bottom one, so a portrait page
// is seen whole; UP and DOWN move a longer one, LEFT, RIGHT, L and R turn the pages, A shows it twice the size (the
// d-pad then moves over it, L and R still turn), a drag on the bottom panel moves it. B goes back to the game's page.
// PDFs are drawn by poppler's pdftoppm, a page at a time in the background, to the run folder (memory): the page
// before stays on the panels until the next is there. The place in each manual is kept for the session, as the reader's.
#include "settings.h"
#include "settings_draw.h"
#include "gamesync.h"
#include <algorithm>
#include <cmath>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

using rnds::Color;

namespace banana
{
	namespace
	{
		constexpr float FOOT = 64;	// the bottom panel's buttons
		bool isFile(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode); }
		std::string lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
		// a folder's pictures in the order a person counts them (page 2 before page 10)
		std::vector<std::string> pictures(const std::string& dir)
		{
			std::vector<std::pair<std::string, std::string>> v;
			if (DIR* d = opendir(dir.c_str()))
			{
				while (dirent* e = readdir(d))
				{
					std::string n = e->d_name, l = lower(n);
					const size_t dot = l.rfind('.');
					const std::string ext = dot == std::string::npos ? "" : l.substr(dot);
					if (n[0] == '.' || (ext != ".png" && ext != ".jpg" && ext != ".jpeg")) continue;
					std::string key;
					for (size_t i = 0; i < l.size();)
					{
						size_t j = i;
						while (j < l.size() && l[j] >= '0' && l[j] <= '9') j++;
						if (j > i) { std::string num = l.substr(i, j - i); if (num.size() < 12) num.insert(0, 12 - num.size(), '0'); key += num; i = j; }
						else key += l[i++];
					}
					v.push_back({ key, dir + "/" + n });
				}
				closedir(d);
			}
			std::sort(v.begin(), v.end());
			std::vector<std::string> out;
			for (auto& p : v) out.push_back(p.second);
			return out;
		}
	}

	struct Settings::Manual
	{
		std::string path, name;
		std::vector<std::string> pics;		// a folder's pictures (empty: a PDF)
		int count = 0, page = 0;			// pages (0: not known yet), the one asked for
		int shown = -1;						// the one in tex
		int zoom = 1, shownZoom = 1;
		float x = 0, y = 0;					// the page's top-left corner off the panel's, device pixels
		bool fromEnd = false;				// (turned back: the page before from its end)
		rnds::TexPtr tex;
		std::string failed;
		std::string out;					// the page as pdftoppm writes it
		wifi::Job job;
		int jobPage = -1, jobZoom = 1;
	};

	// the manual of the game at path: beside it, or in the folders scrapers and other systems keep them in
	std::string Settings::findManual(const std::string& path)
	{
		const size_t slash = path.rfind('/');
		if (slash == std::string::npos) return "";
		const std::string dir = path.substr(0, slash);
		std::string base = path.substr(slash + 1);
		base = base.substr(0, base.rfind('.'));
		for (const char* sub : { "/", "/manuals/", "/media/manuals/", "/media/manual/" })
			for (const char* end : { ".pdf", ".PDF", "-manual.pdf" })
				if (isFile(dir + sub + base + end)) return dir + sub + base + end;
		for (const char* sub : { "/manuals/", "/media/manuals/", "/media/manual/" })
			if (!pictures(dir + sub + base).empty()) return dir + sub + base;
		return "";
	}

	std::string Settings::openManual(const std::string& path, Page back)
	{
		auto m = std::make_shared<Manual>();
		m->path = path;
		m->name = path.substr(path.rfind('/') + 1);
		m->out = runDir + "/manual-page";
		struct stat st;
		if (stat(path.c_str(), &st) != 0) return m->name + " can't be read: is the card in?";
		if (S_ISDIR(st.st_mode))
		{
			m->pics = pictures(path);
			m->count = (int)m->pics.size();
			if (!m->count) return m->name + " has no pictures in it.";
		}
		m->page = std::max(0, readAt(path));
		if (m->count) m->page = std::min(m->page, m->count - 1);
		man = m;
		manBack = back;
		page = MANUAL;
		if (log) log("manual: " + path + (m->count ? ": " + std::to_string(m->count) + " pictures" : ""));
		manualLoad();
		return "";
	}

	void Settings::closeManual()
	{
		if (!man) return;
		keepReadAt(man->path, man->page);
		const std::string out = man->out;
		man.reset();	// (waits for a page being drawn: a second at most)
		unlink((out + ".jpg").c_str());
	}

	// the page asked for, at the size asked for, unless it is there or on its way
	void Settings::manualLoad()
	{
		Manual& m = *man;
		if (m.shown == m.page && m.shownZoom == m.zoom) return;
		if (!m.pics.empty())
		{
			// (the picture is drawn at any size from the one texture)
			if (m.shown != m.page)
			{
				rnds::Bitmap b = rnds::decodeFile(m.pics[m.page]);
				m.tex = b.empty() ? nullptr : be->upload(b, true);
				m.failed = m.tex ? "" : "This page can't be read: " + m.pics[m.page].substr(m.pics[m.page].rfind('/') + 1);
			}
			m.shown = m.page; m.shownZoom = m.zoom;
			manualPlaced();
			return;
		}
		if (m.job.running()) return;	// (one at a time: updateManual asks again when it is done)
		m.jobPage = m.page; m.jobZoom = m.zoom;
		const std::string f = gamesync::shellQuote(m.path), n = std::to_string(m.page + 1);
		// (nice: the menu's own drawing goes first)
		std::string cmd = m.count ? "" : "pdfinfo " + f + " 2>/dev/null | sed -n 's/^Pages: */pages /p'; ";
		cmd += "nice pdftoppm -jpeg -jpegopt quality=88 -singlefile -f " + n + " -l " + n + " -scale-to-x " + std::to_string((int)std::lround(X(640)) * m.zoom) +
			" -scale-to-y -1 " + f + " " + gamesync::shellQuote(m.out) + " 2>&1 && echo drawn";
		m.job.start(cmd, sync);
		if (sync) updateManual();
	}

	// a page drawn in the background: on the panels; true when they change
	bool Settings::updateManual()
	{
		if (page != MANUAL || !man) return false;
		Manual& m = *man;
		std::string out;
		if (!m.job.take(out)) return false;
		if (size_t at = out.find("pages "); at != std::string::npos) m.count = std::max(1, atoi(out.c_str() + at + 6));
		const bool drawn = out.find("drawn\n") != std::string::npos;
		if (m.count && m.page >= m.count) m.page = m.count - 1;	// (a shorter file than when its place was kept)
		if (m.jobPage == m.page && m.jobZoom == m.zoom)
		{
			rnds::Bitmap b;
			if (drawn) b = rnds::decodeFile(m.out + ".jpg");
			if (b.empty())
			{
				m.tex = nullptr;
				m.failed = out.find("not found") != std::string::npos ? "This BananaOS has no PDF reader." : "This page can't be read: the PDF is damaged, or locked with a password.";
				if (log) log("manual: page " + std::to_string(m.page + 1) + " failed: " + out.substr(0, out.find('\n')));
			}
			else { m.tex = be->upload(b, true); m.failed.clear(); }
			m.shown = m.page; m.shownZoom = m.zoom;
			manualPlaced();
			if (sync && log) log("manual: page " + std::to_string(m.page + 1) + " of " + std::to_string(m.count) + ", " + std::to_string(b.w) + "x" + std::to_string(b.h));
		}
		else manualLoad();
		return true;
	}

	// the page's size on the panels, and how far it can move
	void Settings::manualSize(float& w, float& h, float& maxX, float& maxY) const
	{
		const Manual& m = *man;
		w = X(640) * m.zoom;
		h = m.tex && m.tex->w > 0 ? w * m.tex->h / m.tex->w : 0;
		maxX = std::max(0.0f, w - X(640));
		maxY = std::max(0.0f, h - (X(960) - X(FOOT)));
	}
	void Settings::manualPlaced()
	{
		Manual& m = *man;
		float w, h, mx, my;
		manualSize(w, h, mx, my);
		if (m.fromEnd) { m.y = my; m.fromEnd = false; }
		m.x = std::min(std::max(0.0f, m.x), mx);
		m.y = std::min(std::max(0.0f, m.y), my);
	}

	Settings::Result Settings::manualTurn(int d)
	{
		Manual& m = *man;
		const int to = m.page + d;
		if (to < 0 || (m.count && to >= m.count)) return NONE;
		m.page = to;
		m.y = 0; m.fromEnd = false;
		manualLoad();
		return MOVED;
	}
	Settings::Result Settings::manualMove(float dx, float dy)
	{
		Manual& m = *man;
		const float x = m.x, y = m.y;
		m.x += X(dx); m.y += X(dy);
		manualPlaced();
		return m.x != x || m.y != y ? MOVED : NONE;
	}

	Settings::Result Settings::pressManual(Key k)
	{
		if (!man) { page = manBack; return MOVED; }
		Manual& m = *man;
		switch (k)
		{
		case Key::B: page = manBack; closeManual(); return MOVED;
		case Key::L: return manualTurn(-1);
		case Key::R: return manualTurn(1);
		case Key::LEFT: if (m.zoom > 1) return manualMove(-120, 0); return manualTurn(-1);
		case Key::RIGHT: if (m.zoom > 1) return manualMove(120, 0); return manualTurn(1);
		// (past the page's end: the next one, from its start; past its start the one before, from its end)
		case Key::DOWN: if (manualMove(0, 120) == MOVED) return MOVED; return manualTurn(1);
		case Key::UP:
		{
			if (manualMove(0, -120) == MOVED) return MOVED;
			if (m.page == 0) return NONE;
			m.page--; m.fromEnd = true;
			manualLoad();
			return MOVED;
		}
		case Key::A:
		{
			// about the panels' middle
			const float cx = X(320), cy = (X(960) - X(FOOT)) / 2, f = m.zoom > 1 ? 0.5f : 2.0f;
			m.x = (m.x + cx) * f - cx; m.y = (m.y + cy) * f - cy;
			m.zoom = m.zoom > 1 ? 1 : 2;
			manualPlaced();
			manualLoad();
			return MOVED;
		}
		default: return NONE;
		}
	}

	std::vector<Settings::Chip> Settings::manualChips()
	{
		std::vector<Chip> cs = { { Key::B, "B", "Back" } };
		if (man && man->tex) cs.push_back({ Key::A, "A", man->zoom > 1 ? "Whole page" : "Larger" });
		if (man && man->count > 1) cs.push_back({ Key::R, "L / R", "Page", true });
		return cs;
	}

	Settings::Result Settings::touchManual(float cx, float cy)
	{
		if (!man) return NONE;
		if (downY >= 418 && downY <= 466)
		{
			Key k = chipAt(manualChips(), downX);
			return k == Key::NONE ? NONE : pressManual(k);
		}
		const float dx = downX - cx, dy = downY - cy;
		if (std::fabs(dx) < 16 && std::fabs(dy) < 16) return NONE;
		// (a page that fits: a swipe across turns it)
		if (man->zoom == 1 && std::fabs(dx) > 80 && std::fabs(dx) > 2 * std::fabs(dy)) return manualTurn(dx > 0 ? 1 : -1);
		return manualMove(dx, dy);
	}

	void Settings::renderManual()
	{
		if (!man) return;
		Manual& m = *man;
		SPal p = pal(light);
		float w, h, mx, my;
		manualSize(w, h, mx, my);
		// (a page shorter than both panels: from the top)
		for (int s = 0; s < 2; s++)
		{
			beginScreen(s);
			box("screen", false, 0, 0, 640, 480);
			if (m.tex)
			{
				be->pushClip(0, 0, std::round(X(640)), std::round(X(s ? 480 - FOOT : 480)));
				be->draw(m.tex, -std::round(m.x), -std::round(m.y) - (s ? std::round(X(480)) : 0), std::round(w), std::round(h), Color(1, 1, 1, 1));
				be->popClip();
			}
			else if (s == 0)
			{
				box("hero", false, 18, 20, 604, 436);
				icon("gamepad", 50, 56, 3);
				{ AsNamed named(*this); textFit(m.name, true, 22, 170, 88, 420, p.ink, true); }
				wrapped(m.failed.empty() ? "Opening the manual..." : m.failed, 20, 50, 196, 540, 6, p.muted);
			}
			if (s == 1)
			{
				drawChips(manualChips());
				const std::string where = std::to_string(m.page + 1) + (m.count ? " / " + std::to_string(m.count) : "");
				const float ww = text(where, true, 18, 0, 0, p.muted, false, 0, true);
				// (left of the Page button; while the page turned to isn't drawn yet: in the accent)
				std::vector<float> ws, xs = chipXs(manualChips(), ws);
				text(where, true, 18, (m.count > 1 ? xs.back() - 14 : 622) - ww, 435, m.shown == m.page ? p.muted : p.accent);
			}
			be->endScreen();
		}
	}
}
