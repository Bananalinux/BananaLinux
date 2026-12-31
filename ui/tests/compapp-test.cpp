// banana-ui: companion apps (src/compapp.*): the app's companion.conf, its answer about a game, its process (up, crashed,
// hung, asked to end), RetroArch read for it, and its picture and touches on the game panel. The app is this program
// itself, started through companion.conf (stub() below), as small as the contract lets one be (docs/COMPANION-APPS.md).
//   compapp-test [stub's folder for banana-ui's own run (tests/run.sh): written there, nothing tested]
#include "compapp.h"
#include "soft.h"
#include <csignal>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace banana;
using namespace banana::compapp;

static int fails = 0;
#define CHECK(c, what) do { if (!(c)) { fails++; fprintf(stderr, "FAIL %s:%d: %s: %s\n", __FILE__, __LINE__, #c, what); } } while (0)

static double now() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static bool ends(const std::string& s, const std::string& e) { return s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0; }

// ---- the app ----

static volatile sig_atomic_t quit = 0;
static int stub(int argc, char** argv)
{
	if (argc >= 4 && !strcmp(argv[1], "--takes"))
	{
		if (ends(argv[3], "hang.gba")) for (;;) pause();
		return ends(argv[3], "yes.gba") || ends(argv[3], "poke.gba") ? 0 : 1;
	}
	const std::string rom = getenv("BANANA_ROM") ? getenv("BANANA_ROM") : "", view = getenv("BANANA_COMPANION_VIEW") ? getenv("BANANA_COMPANION_VIEW") : "";
	if (ends(rom, "crash.gba")) return 3;
	if (ends(rom, "late.gba")) for (;;) pause();
	if (ends(rom, "deaf.gba")) signal(SIGTERM, SIG_IGN);
	else signal(SIGTERM, [](int) { quit = 1; });
	bovl_shm* o = bovl_open(getenv(BOVL_ENV));
	const int fd = ::open(getenv(BCOMP_ENV), O_RDWR);
	bcomp_shm* c = fd < 0 ? nullptr : (bcomp_shm*)mmap(nullptr, BCOMP_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (!o || !c || c == MAP_FAILED) return 4;
	printf("view %s, a menu's file %s\n", view.c_str(), fcntl(99, F_GETFD) < 0 ? "closed" : "OPEN");
	fflush(stdout);
	bovl_painter_start(o);
	bovl_set_icon(o, nullptr, 0, 0, 1, 2, BOVL_CORNER_TR, 0, 0);
	// a red picture for each opening; a touch draws a green square there; one in the top-right corner closes; the memory
	// asked for and its first byte as the picture's blue square's width
	std::vector<uint32_t> px((size_t)o->width * o->height, 0xff0000);
	uint32_t tail = 0, painted = ~0u;
	bovl_rect dirty{ 0, 0, (int)o->width, (int)o->height };
	bool asked = false, read = false;
	auto square = [&](int x, int y, int w, uint32_t rgb)
	{
		for (int r = y; r < y + 16; r++) for (int q = x; q < x + w; q++)
			if (r >= 0 && q >= 0 && r < (int)o->height && q < (int)o->width) px[(size_t)r * o->width + q] = rgb;
		dirty = bovl_union(dirty, bovl_rect{ x, y, w, 16 });
	};
	if (ends(rom, "helper.gba"))	// (a script that dies and leaves the program it started)
	{
		const pid_t k = fork();
		if (k == 0) for (;;) pause();
		std::ofstream(std::string(getenv("BANANA_DATA")) + "/helper") << k << "\n";
		_exit(5);
	}
	const double from = now();
	while (!quit)
	{
		bovl_touch t;
		while (bovl_touch_next(o, &tail, &t, nullptr))
		{
			if (t.type == BOVL_TOUCH_UP && t.x > (int)o->width - 60 && t.y < 60) bovl_request_open(o, 0);
			else if (t.type != BOVL_TOUCH_UP) square(t.x, t.y, 16, 0x00ff00);
		}
		if (!asked && bcomp_attached(c)) { const bcomp_range r[2] = { { 0x02000010, 2 }, { 0x03000000, 1 } }; bcomp_request(c, r, 2); asked = true; }
		uint64_t f;
		if (asked && !read && bcomp_reply(c, &f)) { read = true; square(32, 32, bcomp_data(c)[1], 0x0000ff); }
		if (bovl_is_open(o) && (dirty.w > 0 || painted != bovl_open_seq(o)))
		{
			const uint32_t q = bovl_open_seq(o);
			if (bovl_paint_xrgb(o, px.data(), o->width, dirty, q)) { dirty = { 0, 0, 0, 0 }; painted = q; }
		}
		if (ends(rom, "dies.gba") && now() - from > 150) raise(SIGSEGV);
		usleep(2000);
	}
	std::ofstream(std::string(getenv("BANANA_DATA")) + "/saved") << "journey\n";
	return 0;
}

static void app(const std::string& dir, const std::string& conf)
{
	mkdir(dir.c_str(), 0755);
	std::ofstream(dir + "/companion.conf") << conf;
	char me[4096];
	const ssize_t n = readlink("/proc/self/exe", me, sizeof me - 1);
	me[n > 0 ? n : 0] = 0;
	unlink((dir + "/stub").c_str());
	if (symlink(me, (dir + "/stub").c_str()) != 0) CHECK(false, "the stand-in app's link");
}
static const char* const GOOD = "# a companion app\napi = 1\nname = Stand-in\nsystems = gba nds\nrun = stub\n";

static bool until(const std::function<bool()>& f, double ms = 3000)
{
	for (const double t = now(); now() - t < ms; usleep(2000)) if (f()) return true;
	return f();
}

int main(int argc, char** argv)
{
	if (ends(argv[0], "/stub")) return stub(argc, argv);
	if (argc > 1) { mkdir(argv[1], 0755); app(std::string(argv[1]) + "/standin", GOOD); return fails ? 1 : 0; }

	char tmp[] = "/tmp/compapp-test-XXXXXX";
	if (!mkdtemp(tmp)) return 2;
	const std::string T = tmp, A = T + "/apps";
	mkdir(A.c_str(), 0755);

	// ---- companion.conf ----
	app(A + "/good", GOOD);
	app(A + "/newer", "api = 2\nsystems = gba\nrun = stub\n");
	app(A + "/outside", "api = 1\nsystems = gba\nrun = ../good/stub\n");
	app(A + "/nosystems", "api = 1\nrun = stub\n");
	mkdir((A + "/noconf").c_str(), 0755);
	auto all = installed(A);
	CHECK(all.size() == 1 && all[0].id == "good" && all[0].name == "Stand-in" && all[0].systems.size() == 2, "the one app that can be used");
	std::string why;
	Def d;
	CHECK(!readDef(A + "/newer", d, &why) && why.find("api 2") != std::string::npos, "a newer contract is said so");
	why.clear();
	CHECK(!readDef(A + "/noconf", d, &why) && why.empty(), "an app that isn't a companion: nothing to say");
	CHECK(installed(T + "/none").empty(), "no apps folder");

	// ---- which games ----
	CHECK(find("gba", "/roms/it's a yes.gba", d, A) && d.id == "good", "a game it takes");
	CHECK(!find("gba", "/roms/no.gba", d, A), "a game it doesn't");
	CHECK(!find("snes", "/roms/yes.gba", d, A), "a system it isn't for (not asked)");
	readDef(A + "/good", d);
	double t0 = now();
	CHECK(!takes(d, "gba", "/roms/hang.gba", 150) && now() - t0 < 1000, "no answer in time is a no");

	// ---- its process ----
	const std::string OV = T + "/overlay.shm", CS = T + "/companion.shm", LOG = T + "/log";
	OverlayFile ov;
	bcomp_shm* cs = nullptr;
	App a;
	const int W = 640, H = 480;
	auto start = [&](const std::string& rom, int ms = 2000)
	{
		a.stop();
		if (cs) bcomp_unmap(cs);
		cs = bcomp_create(CS.c_str());
		CHECK(cs && ov.create(W, H, OV), "the two files");
		return a.start(d, { { "BANANA_ROM", rom }, { "BANANA_DATA", T }, { "BANANA_COMPANION_VIEW", "panel" }, { BOVL_ENV, OV }, { BCOMP_ENV, CS } }, ov, LOG, ms);
	};
	CHECK(!start("crash.gba") && !a.running(), "one that ends as it starts");
	t0 = now();
	CHECK(!start("late.gba", 150) && !a.running() && now() - t0 < 1500, "one that never paints is stopped");
	dup2(1, 99);	// (a file of the menu's that isn't close-on-exec, as the panel's lease)
	CHECK(start("yes.gba") && a.running(), "up and painting");
	close(99);
	{ std::ifstream f(LOG); std::string l; std::getline(f, l); CHECK(l == "view panel, a menu's file closed", l.c_str()); }
	t0 = now();
	a.stop();
	CHECK(!a.running() && access((T + "/saved").c_str(), F_OK) == 0 && now() - t0 < 1000, "asked to end, it keeps its things and does");
	CHECK(start("deaf.gba"), "one that ignores SIGTERM");
	t0 = now();
	a.stop(200);
	CHECK(!a.running() && now() - t0 >= 190 && now() - t0 < 1500, "is made to end");

	// ---- the panel ----
	SoftBackend be(W, H);
	Panel p;
	auto frame = [&] { be.beginScreen(1); be.fill(0, 0, W, H, rnds::Color::hex(0x101010)); p.draw(); be.endScreen(); };
	auto at = [&](int x, int y) { return be.pixels(1)[(size_t)y * W + x] & 0xffffff; };
	CHECK(start("yes.gba"), "up again");
	CHECK(!p.open(&be, 1, 1024, 768, OV), "a picture of another panel's size isn't shown");
	CHECK(p.open(&be, 1, W, H, OV) && p.active() && !p.pagesShown() && p.view() == "game", "the menu till the first picture");
	auto shown = [&] { p.update(now()); return p.pagesShown(); };
	CHECK(until(shown), "its pages show from the start");
	frame();
	CHECK(at(0, 0) == 0xff0000 && at(W - 1, H - 1) == 0xff0000 && p.view() == "pages:app", "all of the panel is its picture");
	CHECK(p.badge() == 2, "its badge");
	p.touch(true, 200, 300, now());
	p.touchMove(400, 100, now());
	CHECK(until([&] { p.update(now()); frame(); return at(405, 105) == 0x00ff00; }), "touches reach it, and what they drew is shown");
	CHECK(at(205, 305) == 0x00ff00 && at(300, 200) == 0xff0000, "only what changed did");
	p.touch(false, W - 10, 10, now());
	CHECK(until([&] { p.update(now()); return !p.pagesShown(); }), "its own Menu closes the pages");
	frame();
	CHECK(at(0, 0) == 0x101010, "the menu's own tiles show");
	p.toggle(now());
	CHECK(until(shown), "and they open again");
	p.showMenu();
	CHECK(!p.pagesShown() && p.active(), "F shows the menu");
	p.update(now());
	CHECK(!p.update(now()), "nothing new: not drawn again");
	bovl_set_icon(ov.raw(), nullptr, 0, 0, 1, 3, BOVL_CORNER_TR, 0, 0);
	CHECK(p.update(now()) && p.badge() == 3, "a new count on the icon is drawn");
	p.toggle(now());
	CHECK(until(shown), "open");
	{
		uint32_t tail = 0;
		bovl_touch e{};
		auto last = [&] { while (bovl_touch_next(ov.raw(), &tail, &e, nullptr)) {} return e.type; };
		p.touch(true, 100, 100, now());
		CHECK(last() == BOVL_TOUCH_DOWN, "a finger down");
		p.showMenu();
		CHECK(last() == BOVL_TOUCH_UP && e.x == 100, "closed under it: lifted for the app");
	}

	// ---- RetroArch, read for it ----
	{
		Relay r;
		r.open(CS);
		double t = 0;
		const std::string probe = r.requests(cs, t);
		CHECK(probe == "READ_CORE_MEMORY 2000000 1\n" && r.requests(cs, t + 100).empty(), "asked first whether it answers, once a second");
		r.feed("READ_CORE_MEMORY 2000000 -1 no memory map defined\n", 50);
		CHECK(r.requests(cs, t + 200).empty() && !r.attached() && !bcomp_attached(cs), "no data yet: not attached");
		CHECK(r.requests(cs, t + 1200) == probe, "asked again");
		r.feed("some log\nREAD_CORE_MEM", 22);
		r.feed("ORY 2000000 7f\n", 15);
		std::string q;
		CHECK(until([&] { q += r.requests(cs, t + 1300); return !q.empty(); }) && r.attached(), "attached: the app asks");
		CHECK(q == "READ_CORE_MEMORY 2000010 2\nREAD_CORE_MEMORY 3000000 1\n", q.c_str());
		const char* const REPLY = "READ_CORE_MEMORY 9999 01\nREAD_CORE_MEMORY 2000010 05 28\nREAD_CORE_MEMORY 3000000 -1 no\n";
		r.feed(REPLY, strlen(REPLY));
		CHECK(cs->status[0] == BCOMP_OK && cs->status[1] == BCOMP_UNMAPPED && bcomp_data(cs)[1] == 0x28, "the answers in the export");
		p.toggle(now());
		CHECK(until([&] { p.update(now()); frame(); return at(32 + 39, 40) == 0x0000ff && at(32 + 41, 40) == 0xff0000; }), "and the app read them");
		// a set RetroArch is slow about: the app gives it up for another; the late answer isn't taken for the new one's
		bcomp_range x{ 0x02000020, 1 };
		bcomp_request(cs, &x, 1);
		CHECK(!r.requests(cs, 5000).empty(), "asked");
		x.addr = 0x02000030;
		bcomp_request(cs, &x, 1);
		CHECK(r.requests(cs, 6000).empty(), "nothing piled on a RetroArch that is paused");
		r.feed("READ_CORE_MEMORY 2000020 11\n", 28);
		uint64_t f;
		CHECK(!bcomp_reply(cs, &f), "the late answer is not the new request's");
		CHECK(r.requests(cs, 6010) == "READ_CORE_MEMORY 2000030 1\n", "then the new one");
		r.feed("READ_CORE_MEMORY 2000030 22\n", 28);
		CHECK(bcomp_reply(cs, &f) && bcomp_data(cs)[0] == 0x22, "answered");
		// an emulator that attaches after all has the export to itself
		cs->pid = 1;
		CHECK(r.requests(cs, 7000).empty() && !r.attached() && bcomp_attached(cs), "gives way to an emulator");
	}
	{
		Relay r;
		r.open(CS);
		CHECK(r.requests(cs, 0).empty() && !r.attached(), "an attached emulator is never asked");
	}

	{
		// a core that is up and has no such address (a Game Boy's, a SNES's) answers too; and one long range, which
		// comes in many pieces
		bcomp_shm* s = bcomp_create((T + "/other.shm").c_str());
		Relay r;
		r.open(T + "/other.shm");
		CHECK(!r.requests(s, 0).empty(), "asked");
		const char* const NO = "READ_CORE_MEMORY 2000000 -1 no descriptor for address\n";
		r.feed(NO, strlen(NO));
		CHECK(r.requests(s, 10).empty() && r.attached(), "another system's core is read too");
		const bcomp_range x{ 0x7e0000, 40000 };
		bcomp_request(s, &x, 1);
		CHECK(r.requests(s, 20) == "READ_CORE_MEMORY 7e0000 40000\n", "a long range");
		std::string l = "READ_CORE_MEMORY 7e0000";
		for (int i = 0; i < 40000; i++) l += " 5a";
		l += "\n";
		for (size_t i = 0; i < l.size(); i += 16384) r.feed(l.data() + i, std::min<size_t>(16384, l.size() - i));
		uint64_t f;
		CHECK(bcomp_reply(s, &f) && s->status[0] == BCOMP_OK && bcomp_data(s)[39999] == 0x5a, "read whole");
		r.close();
		bcomp_unmap(s);
	}

	// ---- an app that ends and leaves a program running ----
	start("helper.gba");
	CHECK(until([&] { return !a.running(); }), "ended");
	{
		int k = 0;
		std::ifstream(T + "/helper") >> k;
		CHECK(k > 0 && until([&] { return kill(k, 0) != 0; }), "what it started ends with it");
	}

	// ---- an app that crashes in the middle ----
	p.close();
	CHECK(start("dies.gba") && p.open(&be, 1, W, H, OV), "up");
	until(shown);
	CHECK(until([&] { return !a.running(); }), "gone");
	p.ended();
	CHECK(!p.active() && !p.pagesShown() && p.view().empty() && p.badge() == 0, "the panel is the menu's again, without an icon");
	p.close();
	ov.close();
	CHECK(access(OV.c_str(), F_OK) != 0, "the overlay's file is gone");
	if (cs) bcomp_unmap(cs);
	if (system(("rm -rf '" + T + "'").c_str()) != 0) {}
	fprintf(stderr, "%s: %d failed\n", fails ? "FAIL" : "ok", fails);
	return fails ? 1 : 0;
}
