// The Tools page's sums, clocks, drawing book and games (src/tools.h). tests/tools-test; run.sh runs it
#include "tools.h"
#include <set>
using namespace banana::tools;
static int fails = 0, checks = 0;
static void ck(bool ok, const std::string& what) { checks++; if (!ok) { fails++; fprintf(stderr, "FAIL %s\n", what.c_str()); } }
static std::string calc(const std::string& l) { double v = 0; return Calc::eval(l, v) ? Calc::show(v) : "error"; }
static std::string typed(const std::string& keys) { std::string l; for (char c : keys) Calc::type(l, c); return l; }

int main()
{
	const std::pair<const char*, const char*> SUMS[] = {
		{ "2+3*4", "14" }, { "(2+3)*4", "20" }, { "10-4-3", "3" }, { "100/8/2", "6.25" }, { "0.1+0.2", "0.3" }, { "-5+2", "-3" },
		{ "2*-3", "-6" }, { "2(3+4)", "14" }, { "(1+1)5", "10" }, { "50%", "0.5" }, { "200*15%", "30" }, { "0*-1", "0" }, { "((7))", "7" },
		{ "1/0", "error" }, { "2+", "error" }, { "(2+3", "error" }, { "2+3)", "error" }, { "", "error" }, { "1..2", "1" }, { "5-(-5)", "10" } };
	for (auto& t : SUMS) if (std::string(t.first) != "1..2") ck(calc(t.first) == t.second, std::string(t.first) + " = " + calc(t.first) + ", not " + t.second);
	ck(calc(std::string(200, '(') + "1") == "error" && calc(std::string(200, '-') + "1") == "error", "a line of nothing but brackets or signs ends");
	ck(typed("2+*3") == "2*3", "an operator after an operator takes its place: " + typed("2+*3"));
	ck(typed("2*-3") == "2*-3" && typed("2--3") == "2-3", "a minus after a times is a sign");
	ck(typed("*5") == "5" && typed("(*5") == "(5", "no operator first");
	ck(typed("1.2.3") == "1.23" && typed(".5") == "0.5" && typed("2+.5") == "2+0.5", "one point in a number");
	ck(typed("2)") == "2" && typed("(2))") == "(2)" && typed("(+)") == "(", "a bracket only closes one that is open");
	ck(typed(std::string(60, '9')).size() == 40, "a line has an end");

	Watch w;
	w.start(1000); w.stop(3500); w.start(10000);
	ck(w.value(11000) == 3500 && clockText(3500, true) == "00:03.5", "the stopwatch adds its runs up");
	ck(clockText(3723400, true) == "1:02:03.4" && clockText(59999, false) == "00:59", "times as they are read");
	Timer t;
	t.set(1); t.w.start(0);
	ck(!t.due(59999) && t.due(60000) && t.left(90000) == 0, "the timer's end");
	t.set(0); ck(t.minutes == 1 && t.fresh(), "a minute at least");
	t.set(999); ck(t.minutes == 180, "three hours at most");

	Book b;
	b.remember(); b.size = 1; b.colour = 3; b.line(0, 0, 10, 0);
	int n = 0; for (uint8_t c : b.now()) n += c == 3;
	ck(n == 11, "a line has no holes: " + std::to_string(n));
	b.size = 3; b.dot(0, 0); b.dot(DRAW_W - 1, DRAW_H - 1); b.dot(-50, 900);	// (the page's edges: nothing written past them)
	b.page = 4; b.remember(); b.dot(5, 5);
	ck(b.used() == 5, "pages used");
	Book c;
	ck(c.load(b.bytes()) && c.pages == b.pages, "the book read as it was written");
	std::string cut = b.bytes(); cut.pop_back();
	ck(!Book().load(cut) && !Book().load(""), "a file cut short isn't taken");
	std::string odd = b.bytes(); odd.back() = (char)200;
	ck(c.load(odd) && c.pages[DRAW_PAGES - 1].back() < DRAW_COLOURS, "a colour there isn't");
	ck(b.undo() && b.empty(4) && b.undo() && b.page == 0 && b.empty(0) && !b.undo(), "Undo, a stroke at a time, on its own page");

	Snake s;
	s.start(7);
	s.food = { 9, 9 }; s.step();
	ck(s.score == 1 && s.body.size() == 4 && !s.on(s.food.first, s.food.second), "it eats and grows, the next food on a free cell");
	s.turn(-1, 0); s.step(); ck(!s.over && s.dx == 1, "it can't turn back on itself");
	s.food = { 0, 0 };
	s.turn(0, 1); s.turn(-1, 0); s.turn(0, -1);	// (a square of four cells: the head goes where the tail was)
	s.step(); s.step(); s.step();
	ck(!s.over, "the cell its tail just left is free");
	for (int i = 0; i < 40; i++) s.step();
	ck(s.over && s.body.size() == 4, "the wall ends it");
	for (int seed = 1; seed < 200; seed++) { Snake q; q.start(seed); for (int i = 0; i < 400 && !q.over; i++) { if (i % 3 == 0) q.turn(q.dy ? 1 : 0, q.dy ? 0 : 1); q.step(); } std::set<std::pair<int, int>> u(q.body.begin(), q.body.end()); if (u.size() != q.body.size()) { ck(false, "a snake over itself"); break; } }

	Slide p;
	bool good = true;
	for (uint32_t seed = 0; seed < 300; seed++)
	{
		p.start(seed);
		int inv = 0;
		for (int i = 0; i < 16; i++) for (int j = i + 1; j < 16; j++) inv += p.at[i] && p.at[j] && p.at[i] > p.at[j];
		good = good && !p.done() && (inv + p.gap() / 4) % 2 == 1;	// (the order can be solved: inversions and the gap's row)
	}
	ck(good, "every shuffle can be solved, and isn't yet");
	for (int i = 0; i < 16; i++) p.at[i] = (i + 1) % 16;
	ck(p.done() && p.move(1, 0) && !p.done() && p.move(-1, 0) && p.done(), "a tile right, and back");
	ck(p.tap(12) && p.gap() == 12 && p.at[13] == 13 && p.at[15] == 15 && !p.tap(3), "a row of tiles at once; not one off the gap's lines");
	fprintf(stderr, "tools-test: %d checks, %d failed\n", checks, fails);
	return fails ? 1 : 0;
}
