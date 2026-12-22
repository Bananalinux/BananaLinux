#pragma once
// banana-ui: what the Tools page's calculator, stopwatch, timer, drawing book and two small games work out, with no
// drawing and no files in it (settings_tools.cpp has those; tests/tools-test.cpp checks this)
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <string>
#include <utility>
#include <vector>

namespace banana::tools
{
	// ---- the calculator: a line of numbers, + - * / %, brackets and signs, worked out in the usual order -------------
	class Calc
	{
	public:
		// false: the line doesn't end well (a missing bracket, two signs in a row) or divides by nought
		static bool eval(const std::string& line, double& out)
		{
			Calc c(line);
			out = c.sum();
			return c.ok && c.at == line.size() && !line.empty() && std::isfinite(out);
		}
		// 12 digits, so 0.1+0.2 is 0.3; "-0" is 0
		static std::string show(double v)
		{
			char b[40];
			snprintf(b, sizeof b, "%.12g", v == 0 ? 0.0 : v);
			return b;
		}
		// may c follow what is typed? (a second point in a number, an operator after an operator: the new one takes the old
		// one's place, so a slip needs no Delete)
		static void type(std::string& line, char c, size_t most = 40)
		{
			auto op = [](char k) { return k == '+' || k == '*' || k == '/'; };
			const char last = line.empty() ? 0 : line.back();
			if (op(c) || c == '-')
			{
				if (op(c) && (last == 0 || last == '(')) return;
				if (op(c) || last == '-' || last == '.') while (!line.empty() && (op(line.back()) || line.back() == '-' || line.back() == '.')) line.pop_back();
				if (op(c) && (line.empty() || line.back() == '(')) return;
			}
			if (c == '%' && !(isdigit((unsigned char)last) || last == ')')) return;
			if (c == ')' && (std::count(line.begin(), line.end(), '(') <= std::count(line.begin(), line.end(), ')') || !(isdigit((unsigned char)last) || last == ')' || last == '%'))) return;
			if (c == '.')
			{
				size_t i = line.size();
				while (i > 0 && isdigit((unsigned char)line[i - 1])) i--;
				if (i > 0 && line[i - 1] == '.') return;
				if (!isdigit((unsigned char)last)) line += '0';
			}
			if (line.size() < most) line += c;
		}

	private:
		explicit Calc(const std::string& l) : s(l) {}
		const std::string& s;
		size_t at = 0;
		int depth = 0;
		bool ok = true;
		char peek() const { return at < s.size() ? s[at] : 0; }
		double sum()
		{
			double v = product();
			while (ok && (peek() == '+' || peek() == '-')) { char c = s[at++]; double w = product(); v = c == '+' ? v + w : v - w; }
			return v;
		}
		double product()
		{
			double v = one();
			for (;;)
			{
				char c = peek();
				// (a number or a bracket right after a bracket multiplies: 2(3+4))
				bool next = c == '(' || (isdigit((unsigned char)c) && at > 0 && (s[at - 1] == ')' || s[at - 1] == '%'));
				if (!ok || (c != '*' && c != '/' && !next)) return v;
				if (!next) at++;
				double w = one();
				if (c == '/') { if (w == 0) ok = false; else v /= w; }
				else v *= w;
			}
		}
		double one()
		{
			double v = 0;
			if (peek() == '-') { at++; return ++depth > 64 ? (ok = false, 0) : (v = -one(), depth--, v); }
			if (peek() == '(')
			{
				at++;
				if (++depth > 64) { ok = false; return 0; }
				v = sum();
				depth--;
				if (peek() != ')') { ok = false; return 0; }
				at++;
			}
			else
			{
				size_t from = at;
				while (isdigit((unsigned char)peek()) || peek() == '.') at++;
				if (from == at) { ok = false; return 0; }
				v = strtod(s.substr(from, at - from).c_str(), nullptr);
			}
			while (peek() == '%') { at++; v /= 100; }
			return v;
		}
	};

	// ---- a clock that runs and stands still; times in ms -------------------------------------------------------------
	struct Watch
	{
		double since = 0, kept = 0;
		bool on = false;
		double value(double now) const { return kept + (on ? now - since : 0); }
		void start(double now) { if (!on) { since = now; on = true; } }
		void stop(double now) { if (on) { kept += now - since; on = false; } }
		void reset() { *this = Watch(); }
	};
	struct Timer
	{
		int minutes = 5;
		Watch w;
		double left(double now) const { return std::max(0.0, minutes * 60000.0 - w.value(now)); }
		bool due(double now) const { return w.on && left(now) <= 0; }
		bool fresh() const { return !w.on && w.kept == 0; }
		void set(int m) { minutes = std::max(1, std::min(180, m)); w.reset(); }
	};
	// 1:02:03.4 (tenths only when asked for)
	inline std::string clockText(double ms, bool tenths)
	{
		long long t = (long long)(ms / 100), s = t / 10;
		char b[40];
		if (s >= 3600) snprintf(b, sizeof b, "%lld:%02lld:%02lld", s / 3600, s / 60 % 60, s % 60);
		else snprintf(b, sizeof b, "%02lld:%02lld", s / 60, s % 60);
		std::string r = b;
		if (tenths) r += "." + std::to_string(t % 10);
		return r;
	}

	// ---- the drawing book: pages of a few colours, a pen, and Undo ----------------------------------------------------
	constexpr int DRAW_W = 150, DRAW_H = 90, DRAW_PAGES = 12, DRAW_COLOURS = 8;
	struct Book
	{
		using Page = std::array<uint8_t, DRAW_W * DRAW_H>;
		std::vector<Page> pages = std::vector<Page>(DRAW_PAGES, blank());
		int page = 0, colour = 1, size = 2;
		std::deque<std::pair<int, Page>> before;	// (a stroke each, the last eight)
		bool changed = false;
		static Page blank() { Page p; p.fill(0); return p; }
		Page& now() { return pages[page]; }
		void remember() { before.push_back({ page, now() }); if (before.size() > 8) before.pop_front(); }
		bool undo()
		{
			if (before.empty()) return false;
			page = before.back().first;
			now() = before.back().second;
			before.pop_back();
			return changed = true;
		}
		void dot(int x, int y)
		{
			const int r = size == 1 ? 0 : size == 2 ? 1 : 3;
			for (int j = -r; j <= r; j++)
				for (int i = -r; i <= r; i++)
				{
					if (i * i + j * j > r * r + 1 || x + i < 0 || y + j < 0 || x + i >= DRAW_W || y + j >= DRAW_H) continue;
					now()[(y + j) * DRAW_W + x + i] = (uint8_t)colour;
				}
			changed = true;
		}
		// (a finger moves many cells between two looks at it: the cells between them too)
		void line(int x0, int y0, int x1, int y1)
		{
			const int n = std::max(1, std::max(std::abs(x1 - x0), std::abs(y1 - y0)));
			for (int i = 0; i <= n; i++) dot(x0 + (int)std::lround((double)(x1 - x0) * i / n), y0 + (int)std::lround((double)(y1 - y0) * i / n));
		}
		bool empty(int p) const { return pages[p] == blank(); }
		int used() const { int n = 0; for (int i = 0; i < DRAW_PAGES; i++) if (!empty(i)) n = i + 1; return n; }
		// the file: a line saying what it is, then the pages' cells as they are
		std::string bytes() const
		{
			std::string s = "banana-drawing 1 150x90x12\n";
			for (auto& p : pages) s.append((const char*)p.data(), p.size());
			return s;
		}
		bool load(const std::string& s)
		{
			const std::string head = "banana-drawing 1 150x90x12\n";
			if (s.compare(0, head.size(), head) != 0 || s.size() != head.size() + pages.size() * pages[0].size()) return false;
			for (size_t i = 0; i < pages.size(); i++)
				for (size_t k = 0; k < pages[i].size(); k++) pages[i][k] = std::min<uint8_t>((uint8_t)s[head.size() + i * pages[0].size() + k], DRAW_COLOURS - 1);
			return true;
		}
	};

	// ---- numbers for the games: the same ones from the same seed ------------------------------------------------------
	struct Dice
	{
		uint32_t s = 1;
		int next(int n) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int)(s % (uint32_t)n); }
	};

	// ---- Snake --------------------------------------------------------------------------------------------------------
	struct Snake
	{
		static constexpr int W = 30, H = 18;
		std::deque<std::pair<int, int>> body;
		std::pair<int, int> food{ 0, 0 };
		int dx = 1, dy = 0, score = 0;
		std::deque<std::pair<int, int>> turns;	// (two quick presses are two turns, not the last one)
		bool over = false;
		Dice dice;
		void start(uint32_t seed)
		{
			dice.s = seed ? seed : 1;
			body = { { 8, 9 }, { 7, 9 }, { 6, 9 } };
			dx = 1; dy = 0; score = 0; over = false;
			turns.clear();
			feed();
		}
		bool on(int x, int y) const { return std::find(body.begin(), body.end(), std::make_pair(x, y)) != body.end(); }
		void feed()
		{
			if ((int)body.size() >= W * H) { over = true; return; }
			int at = dice.next(W * H - (int)body.size());	// (one of the free cells, so a long snake never waits for a free one)
			for (int c = 0; c < W * H; c++)
				if (!on(c % W, c / W) && at-- == 0) { food = { c % W, c / W }; return; }
		}
		void turn(int x, int y)
		{
			const auto last = turns.empty() ? std::make_pair(dx, dy) : turns.back();
			if ((x == -last.first && y == -last.second) || (x == last.first && y == last.second) || turns.size() > 2) return;
			turns.push_back({ x, y });
		}
		void step()
		{
			if (over) return;
			if (!turns.empty()) { dx = turns.front().first; dy = turns.front().second; turns.pop_front(); }
			const int x = body.front().first + dx, y = body.front().second + dy;
			const bool eats = std::make_pair(x, y) == food;
			const auto tail = body.back();
			if (!eats) body.pop_back();	// (its tail moves on: the cell it leaves is free)
			if (x < 0 || y < 0 || x >= W || y >= H || on(x, y)) { if (!eats) body.push_back(tail); over = true; return; }
			body.push_front({ x, y });
			if (eats) { score++; feed(); }
		}
		int pace() const { return std::max(70, 160 - score * 3); }	// ms a step
	};

	// ---- the sliding tiles: 1 to 15 and a gap ---------------------------------------------------------------------------
	struct Slide
	{
		std::array<int, 16> at{};
		int moves = 0;
		void start(uint32_t seed)
		{
			for (int i = 0; i < 16; i++) at[i] = (i + 1) % 16;
			// (shuffled by moving tiles, as half of all orders can't be solved)
			Dice d{ seed ? seed : 1 };
			int last = -1;
			for (int i = 0; i < 300 || done(); i++)
			{
				const int g = gap(), way = d.next(4);
				const int x = g % 4 + (way == 0) - (way == 1), y = g / 4 + (way == 2) - (way == 3);
				if (x < 0 || y < 0 || x > 3 || y > 3 || y * 4 + x == last) continue;
				last = g;
				std::swap(at[g], at[y * 4 + x]);
			}
			moves = 0;
		}
		int gap() const { return (int)(std::find(at.begin(), at.end(), 0) - at.begin()); }
		bool done() const { for (int i = 0; i < 15; i++) if (at[i] != i + 1) return false; return true; }
		// a tile in the gap's row or column: it and those between move towards the gap
		bool tap(int c)
		{
			int g = gap();
			if (c < 0 || c > 15 || c == g || (c / 4 != g / 4 && c % 4 != g % 4)) return false;
			const int by = c / 4 == g / 4 ? (c > g ? 1 : -1) : (c > g ? 4 : -4);
			for (; g != c; g += by) std::swap(at[g], at[g + by]);
			moves++;
			return true;
		}
		bool move(int dx, int dy)	// the tile that can go that way
		{
			const int g = gap(), x = g % 4 - dx, y = g / 4 - dy;
			return x >= 0 && y >= 0 && x < 4 && y < 4 && tap(y * 4 + x);
		}
	};
}
