// banana-ui: the settings screen in the home menu's look (theme "grid", homegrid.cpp): the six categories in their own
// colours, a list of flat rows, a page of its own for a setting with several choices, and the top screen saying what
// is picked. What each row is and does stays in settings.cpp; only its drawing and where a tap lands are here.
//
// Positions are in the RG DDS's own pixels (a 720 line panel), as homegrid.cpp's are; at() makes them layout px.
#include "settings.h"
#include "settings_draw.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace banana
{
	using rnds::Color;

	namespace
	{
		constexpr float Q = 1 / 1.5f;		// a panel pixel in the settings' 640x480 layout
		constexpr uint32_t INK = 0xe8e2d3, MUTED = 0x9a9488, SOFT = 0xc9c3b4, BG = 0x17161c, SHADOW = 0x0e0d12, PLATE = 0x1d1b24,
			PANEL = 0x24212c, OFF = 0x3a3745;

		constexpr float BAR_X = 24, BAR_Y = 12, BAR_W = 186, BAR_H = 66;		// Back, at the bottom panel's top left
		constexpr float FOOT_Y = 640, FOOT_H = 62, FOOT_A = 282, POWER_W = 240;	// what A does, along its bottom
		constexpr float TILE_X = 36, TILE_Y = 112, TILE_W = 284, TILE_H = 234, TILE_DX = 302, TILE_DY = 258;
		constexpr float ROW_X = 36, ROW_Y = 104, ROW_W = 888, ROW_H = 72, ROW_DY = 87;
		constexpr float LIST_TOP = 88, LIST_BOTTOM = 630;	// where the rows are cut off while they scroll
		constexpr int SEGS = 20;
		constexpr float SEG_X = 440, SEG_W = 14, SEG_DX = 18;	// a level's blocks

		uint32_t lit() { return rnds::accent.base & 0xffffff; }
		uint32_t blend(uint32_t a, uint32_t b, float t)
		{
			uint32_t r = 0;
			for (int sh = 0; sh < 24; sh += 8)
			{
				const float x = (float)(a >> sh & 255), y = (float)(b >> sh & 255);
				r |= (uint32_t)std::lround(x + (y - x) * t) << sh;
			}
			return r;
		}
		uint32_t tintOf(const std::string& section)
		{
			static const std::pair<const char*, uint32_t> TINTS[] = {
				{ "Nintendo DS", 0x28504f }, { "Other systems", 0x44376a }, { "Look & sound", 0x4f5a2b },
				{ "Network", 0x1f4c66 }, { "Sleep & power", 0x2f3566 },
			};
			for (auto& t : TINTS) if (section == t.first) return t.second;
			return 0x4a4a55;
		}

		// the choices of one setting: two or three large ones, more as a list
		struct Choices { float x, y, w, h, dy; int rows; };
		Choices choicesOf(int n)
		{
			if (n <= 2) return { 120, 180, 720, 124, 170, 2 };
			if (n == 3) return { 120, 120, 720, 124, 164, 3 };
			if (n == 4) return { 120, 112, 720, 104, 130, 4 };
			return { ROW_X, ROW_Y, ROW_W, ROW_H, ROW_DY, 6 };
		}
	}

	// "Other systems" is named after what runs them, as the Frontend setting has it; Nintendo DS has the 3DS page there
	std::string Settings::shownSection(const std::string& section) const
	{
		if (homeLook && section == "Nintendo DS" && itemByKey("n3ds")) return "DS & 3DS";
		if (!homeLook || section != "Other systems") return section;
		const Item* f = itemByKey("ra_frontend");
		return f && f->at < (int)f->values.size() && f->values[f->at] == "retroarch" ? "RetroArch" : "BananaFront";
	}

	// ... and BananaFront has BananaOS's own bunch (32 px: whole steps up to the tile's and the banner's sizes)
	std::string Settings::shownIcon(const std::string& section) const
	{
		if (shownSection(section) == "BananaFront") return "../../banana/banana-32";
		auto it = groupIcon.find(section);
		return it == groupIcon.end() ? "" : it->second;
	}

	bool Settings::opensChoices(const Item& it) const
	{
		return homeLook && it.kind == Item::CHOICE && it.values.size() > 1 && switchOf(it) < 0 && it.key != "theme" && it.key != "language";
	}

	// ---- the pieces ------------------------------------------------------------------------------------------------
	// a flat box: an outline, one colour, a hard shadow
	void Settings::flat(float x, float y, float w, float h, float radius, float border, uint32_t line, uint32_t bg, float shadow)
	{
		const int dw = (int)std::lround(X(w * Q)), dh = (int)std::lround(X(h * Q));
		if (dw <= 0 || dh <= 0) return;
		char key[96];
		snprintf(key, sizeof key, "flat:%d,%d,%d,%d,%06x,%06x,%d", dw, dh, (int)radius, (int)border, line, bg, (int)shadow);
		auto it = cache.find(key);
		if (it == cache.end())
		{
			rnds::BoxStyle st;
			st.radius = X(radius * Q); st.border = X(border * Q); st.borderColor = Color::hex(line); st.bg = Color::hex(bg);
			if (shadow > 0) st.shadows.push_back({ X(shadow * Q), X(shadow * Q), 0, Color::hex(SHADOW), false });
			rnds::PaintedBox pb = rnds::paintBox(st, dw, dh);
			Cached c;
			c.tex = be->upload(pb.bmp, true);
			c.ox = pb.originX; c.oy = pb.originY;
			it = put(key, c, pb.bmp);
		}
		const Cached& c = keep(it);
		be->draw(c.tex, std::round(X(x * Q)) - c.ox, std::round(X(y * Q)) - c.oy, (float)c.tex->w, (float)c.tex->h, Color(1, 1, 1, 1));
	}

	void Settings::solid(float x, float y, float w, float h, uint32_t c)
	{
		const float x0 = std::round(X(x * Q)), y0 = std::round(X(y * Q));
		be->fill(x0, y0, std::round(X((x + w) * Q)) - x0, std::round(X((y + h) * Q)) - y0, Color::hex(c));
	}

	// a line of text, its middle at cy; align 0 from x on, 1 around it, 2 up to it. Too long for w: "...", or scrolling
	// while picked. Returns the width it takes
	float Settings::label(const std::string& t, float size, float x, float cy, float w, uint32_t c, int align, bool picked)
	{
		if (t.empty()) return 0;
		size *= Q; w *= Q; x *= Q;
		const float tw = text(t, true, size, 0, 0, Color::hex(c), false, 0, true);
		const float top = cy * Q - size * 0.6f, take = std::min(tw, w), at = align == 1 ? x - take / 2 : align == 2 ? x - take : x;
		if (tw <= w) text(t, true, size, at, top, Color::hex(c));
		else textFit(t, true, size, at, top, w, Color::hex(c), picked);
		return take / Q;
	}

	// an icon in a square of `size`, around cx and cy
	void Settings::iconAt(const std::string& name, float cx, float cy, float size)
	{
		icon(name, -10000, -10000, 1);	// (into the cache; off screen)
		auto it = cache.find("icon:" + name);
		if (it == cache.end() || !it->second.tex) return;
		const Cached& c = keep(it);
		const float fit = X(size * Q) / std::max(c.tex->w, c.tex->h), w = std::round(c.tex->w * fit), h = std::round(c.tex->h * fit);
		be->draw(c.tex, std::round(X(cx * Q) - w / 2), std::round(X(cy * Q) - h / 2), w, h, Color(1, 1, 1, 1));
	}

	void Settings::ring(float x, float y, float w, float h) { flat(x - 12, y - 12, w + 24, h + 24, 24, 7, lit(), BG, 0); }

	// the home menu's ground: one dark colour with small dots
	void Settings::backdrop()
	{
		float x = 0, w = 640;
		screenSpan(x, w);
		const int dw = (int)std::lround(X(w)), dh = (int)std::lround(X(480));
		const float dx = std::round(X(x));
		be->fill(dx, 0, (float)dw, (float)dh, Color::hex(BG));
		const std::string key = "dots:" + std::to_string(dw) + "x" + std::to_string(dh);
		auto it = cache.find(key);
		if (it == cache.end())
		{
			rnds::Bitmap b;
			b.w = dw; b.h = dh; b.alpha = true;
			b.px.assign((size_t)dw * dh, 0);
			const int gap = std::max(2, (int)X(12 * Q)), dot = std::max(1, (int)X(3 * Q));
			for (int r = 0; r < dh; r++)
				for (int c = 0; c < dw; c++)
					if (c % gap < dot && r % gap < dot) b.px[(size_t)r * dw + c] = 9;
			Cached c;
			c.tex = be->upload(b, false);
			it = put(key, c, b);
		}
		be->draw(keep(it).tex, dx, 0, (float)dw, (float)dh, Color(1, 1, 1, 1));
	}

	// the bottom panel's frame: Back and the page's name along the top, what A (and Y) do along the bottom
	void Settings::frameBar(const std::string& back, const std::string& title, const std::string& right)
	{
		flat(BAR_X, BAR_Y, BAR_W, BAR_H, 15, 5, INK, PLATE, 5);
		const float cy = BAR_Y + BAR_H / 2;
		const float bw = label("B", 32, BAR_X + 24, cy, 40, lit());
		label(back, 30, BAR_X + 24 + bw + 14, cy, BAR_W - 24 - bw - 14 - 18, INK);
		label(title, 39, 480, cy, 500, INK, 1);
		if (!right.empty()) label(right, 30, 930, cy, 180, MUTED, 2);
	}
	void Settings::frameFoot(const std::string& a, bool power)
	{
		if (power)
		{
			flat(24, FOOT_Y, POWER_W, FOOT_H, 15, 5, INK, PLATE, 5);
			const float yw = label("Y", 32, 60, FOOT_Y + FOOT_H / 2, 40, lit());
			label("Power", 30, 60 + yw + 14, FOOT_Y + FOOT_H / 2, POWER_W - 70 - yw, INK);
		}
		if (a.empty()) return;
		const float x = power ? FOOT_A : 24, w = 936 - x;
		const uint32_t on = rnds::inkOn(rnds::accent.base) & 0xffffff;
		flat(x, FOOT_Y, w, FOOT_H, 15, 5, lit(), lit(), 5);
		const float tw = std::min(w - 120, text(a, true, 33 * Q, 0, 0, Color(), false, 0, true) / Q), aw = text("A", true, 33 * Q, 0, 0, Color(), false, 0, true) / Q;
		const float at = x + (w - tw - aw - 18) / 2;
		label("A", 33, at, FOOT_Y + FOOT_H / 2, 60, on);
		label(a, 33, at + aw + 18, FOOT_Y + FOOT_H / 2, w - 120, on, 0, true);
	}

	// ---- the top screen --------------------------------------------------------------------------------------------
	// the status bar and the category's colour under it, as the home menu's banner; the strip's facts along the bottom
	void Settings::topFrame(uint32_t tint, const std::vector<std::pair<std::string, std::string>>& facts, float& L, float& R)
	{
		backdrop();
		float lx = 0, lw = 640;
		screenSpan(lx, lw);
		L = lx / Q; R = (lx + lw) / Q;
		const float bw = label("BANANA", 32, L + 28, 30, 300, lit());
		label("OS", 32, L + 28 + bw + 2, 30, 80, INK);
		if (status)
		{
			float x = R - 28;
			rawText = true;
			x -= label(status->clockText(), 32, x, 30, 240, INK, 2) + 24;
			const float level = status->battery();
			const std::string mode = status->batteryMode();
			if (level >= 0 && !mode.empty())
			{
				x -= 50;
				solid(x, 19, 44, 24, INK); solid(x + 4, 23, 36, 16, BG); solid(x + 44, 26, 5, 10, INK);
				solid(x + 6, 25, std::max(3.0f, std::round(32 * std::min(1.0f, level))), 12, status->charging() ? lit() : level <= 0.15f ? 0xd9523f : INK);
				if (mode == "text") { x -= 10; x -= label(std::to_string((int)std::lround(level * 100)) + "%", 28, x, 31, 120, INK, 2); }
				x -= 24;
			}
			if (status->online()) { x -= 32; for (int i = 0; i < 4; i++) solid(x + i * 8, 37 - i * 6, 5, 6 + i * 6, INK); x -= 24; }
			label(status->dateText(), 28, x, 31, 260, MUTED, 2);
			rawText = false;
		}
		solid(L, 60, R - L, 540, tint);
		solid(L, 60, R - L, 4, INK); solid(L, 596, R - L, 4, INK);
		const float step = facts.empty() ? 0 : (R - L - 126 - 40) / facts.size();
		for (size_t i = 0; i < facts.size(); i++)
		{
			label(facts[i].first, 36, L + 126 + i * step, 640, step - 24, INK, 0, true);
			label(facts[i].second, 24, L + 126 + i * step, 682, step - 24, MUTED);
		}
	}

	// the picked thing: its icon on a plate, where it is, its name and what it is. A long explanation takes the banner's
	// whole width under a smaller plate; `body` then says where, for what the caller draws there itself
	void Settings::topAbout(const std::string& iconName, uint32_t tint, const std::string& where, const std::string& name,
		const std::string& help, float L, float R, bool compact)
	{
		static const float SIZES[] = { 22, 20, 18 };
		const float tx = L + 558, tw = R - 60 - tx;
		auto lines = [&](float size, float w)
		{
			rnds::TextStyle st;
			st.font = this->R; st.size = size;
			return (int)rnds::layoutWrap(rnds::utf8to32(lang::tr(help)), st, (int)(w * Q), 0).size();
		};
		auto fits = [&](float size, float w, float h, int& n) { n = lines(size, w); return (n - 1) * std::round(size * 1.4f) + size * 1.3f <= h * Q; };
		auto nameAt = [&](float x, float cy, float w)
		{
			float size = 60;
			while (size > 40 && text(name, true, size * Q, 0, 0, Color(), false, 0, true) > w * Q) size -= 6;
			label(name, size, x, cy, w, INK, 0, true);
		};
		int n = 0;
		if (!compact)
		{
			bool ok = false;
			float size = SIZES[0];
			for (float z : SIZES) if (!ok && fits(z, tw, 270, n)) { ok = true; size = z; }
			if (ok)
			{
				flat(L + 126, 150, 360, 360, 21, 6, INK, blend(tint, BG, 0.55f), 12);
				iconAt(iconName, L + 306, 330, 256);
				label(where, 30, tx, 176, tw, SOFT);
				nameAt(tx, 232, tw);
				solid(tx, 286, tw, 4, blend(tint, INK, 0.45f));
				if (!help.empty()) wrapped(help, size, tx * Q, 312 * Q, tw * Q, n, Color::hex(INK));
				return;
			}
		}
		flat(L + 60, 92, 150, 150, 21, 6, INK, blend(tint, BG, 0.55f), 8);
		iconAt(iconName, L + 135, 167, 96);
		label(where, 30, L + 246, 124, R - 60 - (L + 246), SOFT);
		nameAt(L + 246, 184, R - 60 - (L + 246));
		solid(L + 60, 268, R - L - 120, 4, blend(tint, INK, 0.45f));
		if (help.empty()) return;
		float size = 16;
		const float w = R - L - 120;
		for (float z : { 22.0f, 20.0f, 18.0f, 17.0f, 16.0f }) if (fits(z, w, 300, n)) { size = z; break; }
		n = std::min(n, (int)((300 * Q - size * 1.3f) / std::round(size * 1.4f)) + 1);
		wrapped(help, size, (L + 60) * Q, 286 * Q, w * Q, n, Color::hex(INK));
	}

	// ---- the categories --------------------------------------------------------------------------------------------
	void Settings::homeGroups()
	{
		const int g0 = std::max(0, std::min(gsel, (int)groups.size() - 1)), n = std::min(6, gridCount());
		const uint32_t tint = tintOf(groups[g0]);
		// the category's first word: how much is in it, and the setting or two most looked up
		std::vector<std::pair<std::string, std::string>> facts = { { std::to_string(groupEnd(g0) - groupStart(g0)), "Settings" } };
		auto fact = [&](const Item* it) { if (it && it->at >= 0 && it->at < (int)it->names.size()) facts.push_back({ it->names[it->at], it->label }); };
		if (groups[g0] == "Look & sound")
		{
			for (auto& it : items) if (it.kind == Item::VOLUME) { fact(&it); break; }
			fact(itemByKey("clock"));
		}
		else fact(groups[g0] == "Nintendo DS" ? itemByKey("nds_emulator") : groups[g0] == "Other systems" ? itemByKey("ra_frontend") : &items[groupStart(g0)]);

		float L, R;
		beginScreen(0);
		topFrame(tint, facts, L, R);
		topAbout(shownIcon(groups[g0]), tint, "Settings", shownSection(groups[g0]), groupAbout(g0), L, R);
		be->endScreen();

		beginScreen(1);
		backdrop();
		frameBar("Close", "Settings", "");
		advance();
		aGroup = -1;	// (the list starts still when a group opens)
		ring(TILE_X + gsel % 3 * TILE_DX, TILE_Y + gsel / 3 * TILE_DY, TILE_W, TILE_H);
		for (int g = 0; g < n; g++)
		{
			const float x = TILE_X + g % 3 * TILE_DX, y = TILE_Y + g / 3 * TILE_DY;
			flat(x, y, TILE_W, TILE_H, 15, 5, INK, tintOf(groups[g]), 6);
			iconAt(shownIcon(groups[g]), x + TILE_W / 2, y + 94, 128);
			label(shownSection(groups[g]), 33, x + TILE_W / 2, y + 192, TILE_W - 28, INK, 1, g == gsel);
		}
		frameFoot("Open", powerGroup() >= 0);
		be->endScreen();
	}

	// ---- a category's list -----------------------------------------------------------------------------------------
	void Settings::homeList()
	{
		const Item& cur = items[sel];
		const int gb = groupStart(groupOf(sel)), ge = groupEnd(groupOf(sel)), rows = listRows();
		std::vector<std::string> path = sectionPath(cur.section);
		const uint32_t tint = tintOf(path[0]);
		std::string where;
		for (auto& p : path) { p = lang::tr(shownSection(p)); where += (where.empty() ? "" : " > ") + p; }

		bool nameValue = false;
		const std::string now = armed == sel ? "" : rowValue(sel, nameValue);
		std::vector<std::pair<std::string, std::string>> facts;
		if (!now.empty()) facts.push_back({ now, "Now" });
		std::string help = helpOf(sel);
		// (a setting with several choices explains them on its own page)
		if (switchOf(cur) >= 0 && cur.at < (int)cur.hints.size() && !cur.hints[cur.at].empty()) help = lang::tr(help) + " " + lang::tr(cur.hints[cur.at]);
		const bool scrape = cur.key == "scrape" && scraping(), sync = cur.key == "hs_sync" && syncing(), facts0 = cur.key == "about" && !aboutFacts.empty();
		if (scrape) help = "Fetching covers and title screens. The menu shows them as they come, and it carries on if you leave this screen.";
		if (sync) help = "Syncing with " + (homeServer().empty() ? std::string("the server") : homeServer()) + ". It carries on if you leave this screen; the library shows the new games when it's done.";
		if (facts0) help.clear();
		float L, R;
		beginScreen(0);
		{ AsNamed named(*this, nameValue); topFrame(tint, facts, L, R); }
		topAbout(cur.icon, tint, where, cur.label, help, L, R, scrape || sync || facts0);
		if (scrape) scrapeBar(50, 330, 540);
		if (sync) syncBar(50, 330, 540);
		if (facts0)
		{
			const float lh = std::min(36.0f, 306.0f / aboutFacts.size());
			float y = 288 + lh / 2;
			for (const auto& f : aboutFacts)
			{
				label(f.first, 24, L + 60, y, 300, SOFT);
				label(f.second, 24, L + 380, y, R - 60 - (L + 380), INK);
				y += lh;
			}
		}
		be->endScreen();

		beginScreen(1);
		backdrop();
		char count[32] = "";
		if (ge - gb > rows) snprintf(count, sizeof count, "%d / %d", sel - gb + 1, ge - gb);
		rawText = true;
		frameBar(lang::tr("Back"), path.back(), count);
		rawText = false;
		advance();
		be->pushClip(0, X(LIST_TOP * Q), X(640), X((LIST_BOTTOM - LIST_TOP) * Q));
		ring(ROW_X, ROW_Y + (sel - aTop) * ROW_DY, ROW_W, ROW_H);	// (on its row at once; only the list glides)
		const int r0 = std::max(gb, (int)std::floor(aTop)), r1 = std::min(ge, (int)std::ceil(aTop) + rows);
		for (int i = r0; i < r1; i++)
		{
			const Item& it = items[i];
			const bool on = i == sel;
			const float y = ROW_Y + (i - aTop) * ROW_DY, cy = y + ROW_H / 2, right = ROW_X + ROW_W;
			flat(ROW_X, y, ROW_W, ROW_H, 15, 5, INK, PANEL, 5);
			auto arrowAt = [&](bool r, float x, uint32_t c) { arrow(r, x * Q, cy * Q - 6.5f, Color::hex(c)); };
			const int sw = switchOf(it);
			if (sw >= 0)
			{
				label(it.label, 33, ROW_X + 30, cy, right - 140 - ROW_X - 30, INK, 0, on);
				flat(right - 114, y + 15, 84, 42, 12, 4, INK, sw ? lit() : OFF, 0);
				flat(right - 114 + (sw ? 44 : 8), y + 23, 32, 26, 5, 0, INK, INK, 0);
				continue;
			}
			bool named = false;
			const std::string v = rowValue(i, named);
			const bool level = (it.kind == Item::BRIGHTNESS || it.kind == Item::VOLUME) && it.names.size() > 1;
			if (level)
			{
				label(it.label, 33, ROW_X + 30, cy, SEG_X - 40 - ROW_X - 30, INK, 0, on);
				const int full = (int)std::lround((float)it.at / (it.names.size() - 1) * SEGS);
				for (int k = 0; k < SEGS; k++) solid(SEG_X + k * SEG_DX, y + 20, SEG_W, 32, k < full ? lit() : OFF);
				label(v, 30, right - 30, cy, 90, INK, 2);
				if (on) arrowAt(false, SEG_X - 26, lit());
				continue;
			}
			const bool steps = !v.empty() && it.kind == Item::CHOICE && it.key != "language", opens = it.kind == Item::PAGE || it.key == "language";
			const uint32_t vc = armed == i ? lit() : steps ? lit() : MUTED;
			const float vr = steps || opens ? right - 62 : right - 30;
			float vw;
			{ AsNamed n(*this, named); vw = label(v, 30, vr, cy, 400, vc, 2, on); }
			label(it.label, 33, ROW_X + 30, cy, vr - vw - (steps ? 40 : 0) - 24 - ROW_X - 30, INK, 0, on);
			if (steps || opens) arrowAt(true, right - 46, steps ? lit() : INK);
			if (steps) arrowAt(false, vr - vw - 28, lit());
		}
		be->popClip();
		frameFoot(actName(), false);
		be->endScreen();
	}

	// ---- one setting's choices -------------------------------------------------------------------------------------
	void Settings::homeChoices()
	{
		const Item& cur = items[sel];
		const int n = (int)cur.names.size();
		const Choices c = choicesOf(n);
		chAt = std::max(0, std::min(chAt, n - 1));
		chTop = std::max(chAt - c.rows + 1, std::min(chTop, chAt));
		const uint32_t tint = tintOf(sectionPath(cur.section)[0]);
		const bool hinted = chAt < (int)cur.hints.size() && !cur.hints[chAt].empty();
		std::vector<std::pair<std::string, std::string>> facts;
		if (cur.at >= 0 && cur.at < n) facts.push_back({ cur.names[cur.at], "Now" });
		float L, R;
		beginScreen(0);
		topFrame(tint, facts, L, R);
		topAbout(cur.icon, tint, cur.label, cur.names[chAt], hinted ? cur.hints[chAt] : helpOf(sel), L, R);
		be->endScreen();

		beginScreen(1);
		backdrop();
		char count[32] = "";
		if (n > c.rows) snprintf(count, sizeof count, "%d / %d", chAt + 1, n);
		frameBar("Back", cur.label, count);
		ring(c.x, c.y + (chAt - chTop) * c.dy, c.w, c.h);
		const bool large = c.h > 80;
		const float sq = large ? 40 : 34;
		for (int i = chTop; i < std::min(n, chTop + c.rows); i++)
		{
			const float y = c.y + (i - chTop) * c.dy, cy = y + c.h / 2;
			flat(c.x, y, c.w, c.h, 15, 5, INK, PANEL, 5);
			flat(c.x + 34, cy - sq / 2, sq, sq, 10, 5, INK, PLATE, 0);
			if (i == cur.at) solid(c.x + 34 + 11, cy - sq / 2 + 11, sq - 22, sq - 22, lit());
			label(cur.names[i], large ? 42 : 33, c.x + 34 + sq + 34, cy, c.w - 34 - sq - 34 - 30, INK, 0, i == chAt);
		}
		frameFoot("Use this", false);
		be->endScreen();
		aMoving = false;
	}

	Settings::Result Settings::pressChoices(Key k)
	{
		const int n = (int)items[sel].names.size(), rows = choicesOf(n).rows;
		auto to = [&](int at) { at = std::max(0, std::min(n - 1, at)); if (at == chAt) return NONE; chAt = at; return MOVED; };
		switch (k)
		{
		case Key::UP: return to(chAt - 1);
		case Key::DOWN: return to(chAt + 1);
		case Key::L: return to(chAt - rows);
		case Key::R: return to(chAt + rows);
		case Key::A:
		{
			const int at = chAt;
			chRow = -1;
			return at == items[sel].at ? MOVED : change(1, at);
		}
		case Key::B: chRow = -1; return MOVED;
		case Key::START: chRow = -1; mOpen = false; return CLOSED;
		default: return NONE;
		}
	}

	// ---- touch -----------------------------------------------------------------------------------------------------
	// the finger lifted at y (it went down at downX, downY), in layout px
	Settings::Result Settings::touchGrid(float y)
	{
		const float px = downX / Q, py = downY / Q, uy = y / Q;
		const bool back = px < BAR_X + BAR_W + 12 && py < BAR_Y + BAR_H + 8, foot = py >= FOOT_Y - 6;
		if (inGroups)
		{
			if (back) return pressGroups(Key::B);
			if (foot) return pressGroups(powerGroup() >= 0 && px < FOOT_A - 9 ? Key::Y : Key::A);
			for (int g = 0; g < std::min(6, gridCount()); g++)
			{
				const float tx = TILE_X + g % 3 * TILE_DX, ty = TILE_Y + g / 3 * TILE_DY;
				if (px < tx || px > tx + TILE_W || py < ty || py > ty + TILE_H) continue;
				if (g != gsel) { gsel = g; return MOVED; }
				return pressGroups(Key::A);
			}
			return NONE;
		}
		if (choosing())
		{
			if (back) return pressChoices(Key::B);
			if (foot) return pressChoices(Key::A);
			const int n = (int)items[sel].names.size();
			const Choices c = choicesOf(n);
			if (std::fabs(uy - py) > 60) return n > c.rows ? pressChoices(uy < py ? Key::R : Key::L) : NONE;
			const int r = (int)std::floor((py - c.y) / c.dy);
			if (r < 0 || r >= c.rows || chTop + r >= n || py - c.y - r * c.dy > c.h || px < c.x || px > c.x + c.w) return NONE;
			chAt = chTop + r;
			return pressChoices(Key::A);
		}
		if (back) return press(Key::B);
		if (foot) return actName().empty() ? NONE : press(Key::A);
		const int gb = groupStart(groupOf(sel)), ge = groupEnd(groupOf(sel)), rows = listRows();
		if (std::fabs(uy - py) > 60)	// a swipe up or down: a page of the list
		{
			top = std::max(gb, std::min(std::max(gb, ge - rows), top + (uy < py ? rows : -rows)));
			sel = std::max(top, std::min(sel, top + rows - 1));
			armed = -1;
			if (items[sel].kind == Item::INFO) refreshInfo();
			return MOVED;
		}
		const int r = (int)std::floor((py - ROW_Y) / ROW_DY), i = top + r;
		if (r < 0 || r >= rows || i >= ge || py - ROW_Y - r * ROW_DY > ROW_H || px < ROW_X || px > ROW_X + ROW_W) return NONE;
		const Item& it = items[i];
		if ((it.kind == Item::BRIGHTNESS || it.kind == Item::VOLUME) && px >= SEG_X - 50 && px < SEG_X + SEGS * SEG_DX + 10)
		{
			// a level's blocks, picked or not: up to the one under the finger
			sel = i; armed = -1;
			const int n = (int)it.values.size() - 1;
			const float f = (px - SEG_X) / (SEGS * SEG_DX);
			const int at = std::max(0, std::min(n, (int)std::lround(f * n)));
			return at == it.at ? MOVED : change(1, at);
		}
		if (i != sel)
		{
			sel = i; armed = -1;
			if (it.kind == Item::INFO) refreshInfo();
			return MOVED;
		}
		if (it.kind == Item::CHOICE && switchOf(it) < 0 && it.key != "language")
		{
			// the arrows step; the rest of the row opens the choices
			if (px >= ROW_X + ROW_W - 62) return change(1);
			bool named = false;
			const float vw = std::min(400.0f, text(rowValue(i, named), true, 30 * Q, 0, 0, Color(), false, 0, true) / Q), left = ROW_X + ROW_W - 62 - vw;
			if (px >= left - 60 && px < left) return change(-1);
		}
		return press(Key::A);
	}
}
