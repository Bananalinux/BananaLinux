// banana-ui: companion apps (compapp.h)
#include "compapp.h"
#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <fstream>
#include <sstream>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifndef SYS_close_range
#define SYS_close_range 436	// (the same on every architecture; headers before Linux 5.9 lack it)
#endif

extern char** environ;

namespace banana::compapp
{
	namespace
	{
		double monoMs() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }

		std::string trim(const std::string& s)
		{
			const size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
			return a == std::string::npos ? "" : s.substr(a, b - a + 1);
		}

		// the program in a process group of its own, in its folder. What the child needs is made before the fork: banana-ui
		// has threads, and between fork and exec only plain system calls are safe then
		pid_t spawn(const Def& d, const std::vector<std::string>& args, const App::Env& env, const std::string& log)
		{
			std::vector<std::string> es;
			for (char** e = environ; *e; e++)
			{
				const std::string s = *e, k = s.substr(0, s.find('='));
				if (std::none_of(env.begin(), env.end(), [&](const std::pair<std::string, std::string>& v) { return v.first == k; })) es.push_back(s);
			}
			for (auto& v : env) es.push_back(v.first + "=" + v.second);
			std::vector<char*> argv{ const_cast<char*>(d.exe.c_str()) }, envp;
			for (auto& a : args) argv.push_back(const_cast<char*>(a.c_str()));
			argv.push_back(nullptr);
			for (auto& e : es) envp.push_back(const_cast<char*>(e.c_str()));
			envp.push_back(nullptr);
			const pid_t parent = getpid(), pid = fork();
			if (pid != 0) return pid;
			setsid();
			prctl(PR_SET_PDEATHSIG, SIGTERM);	// (never left behind by a menu that crashed)
			if (getppid() != parent) _exit(127);
			signal(SIGPIPE, SIG_DFL);
			sigset_t none;
			sigemptyset(&none);
			sigprocmask(SIG_SETMASK, &none, nullptr);
			const int nul = ::open("/dev/null", O_RDWR);
			int out = log.empty() ? -1 : ::open(log.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
			if (out < 0) out = nul;
			dup2(nul, 0);
			dup2(out, 1);
			dup2(out, 2);
			// nothing of the menu's: the panel's lease above all (it isn't close-on-exec, for the emulator), which would live
			// on in the app after the game let go of it
			if (syscall(SYS_close_range, 3u, ~0u, 0u) != 0) for (int i = 3; i < 1024; i++) ::close(i);
			if (chdir(d.dir.c_str()) != 0) _exit(127);
			execve(d.exe.c_str(), argv.data(), envp.data());
			_exit(127);
		}

		// the child reaped within ms: its status (else -1, still there)
		int reap(pid_t pid, int ms)
		{
			const double until = monoMs() + ms;
			for (;;)
			{
				int st = 0;
				const pid_t w = waitpid(pid, &st, WNOHANG);
				if (w == pid) return st;
				if (w < 0 && errno != EINTR) return 0;	// (none such)
				if (monoMs() >= until) return -1;
				usleep(2000);
			}
		}

		void end(pid_t pid, int graceMs)
		{
			if (pid <= 0) return;
			::kill(-pid, SIGTERM);
			if (reap(pid, graceMs) != -1) { ::kill(-pid, SIGKILL); return; }	// (and whatever it started)
			fprintf(stderr, "banana-ui: companion app: didn't end in %d ms: killed\n", graceMs);
			::kill(-pid, SIGKILL);
			reap(pid, 1000);
		}
	}

	std::string appsDir()
	{
		const char* e = getenv("BANANA_COMPANION_APPS");
		return e && *e ? e : "/data/store/apps";
	}

	bool readDef(const std::string& dir, Def& out, std::string* why)
	{
		std::ifstream f(dir + "/companion.conf");
		if (!f) return false;
		auto no = [&](const std::string& w) { if (why) *why = w; return false; };
		Def d;
		d.dir = dir;
		d.id = dir.substr(dir.rfind('/') + 1);
		d.name = d.id;
		int api = 0;
		std::string run;
		for (std::string ln; std::getline(f, ln);)
		{
			ln = trim(ln);
			const size_t eq = ln.find('=');
			if (ln.empty() || ln[0] == '#' || eq == std::string::npos) continue;
			const std::string k = trim(ln.substr(0, eq)), v = trim(ln.substr(eq + 1));
			if (k == "api") api = atoi(v.c_str());
			else if (k == "name" && !v.empty()) d.name = v;
			else if (k == "run") run = v;
			else if (k == "systems") { std::istringstream is(v); for (std::string s; is >> s;) d.systems.push_back(s); }
		}
		if (api != API) return no("made for companion api " + std::to_string(api) + ", this BananaOS has " + std::to_string(API));
		if (run.empty() || run[0] == '/' || ("/" + run + "/").find("/../") != std::string::npos) return no("no program in its folder (run)");
		if (d.systems.empty()) return no("no systems");
		d.exe = dir + "/" + run;
		if (access(d.exe.c_str(), X_OK) != 0) return no(run + " can't be run");
		out = d;
		return true;
	}

	std::vector<Def> installed(const std::string& root)
	{
		std::vector<std::string> names;
		if (DIR* d = opendir(root.c_str()))
		{
			while (dirent* e = readdir(d)) if (e->d_name[0] != '.') names.push_back(e->d_name);
			closedir(d);
		}
		std::sort(names.begin(), names.end());
		std::vector<Def> r;
		for (auto& n : names)
		{
			Def d;
			std::string why;
			if (readDef(root + "/" + n, d, &why)) r.push_back(d);
			else if (!why.empty()) fprintf(stderr, "banana-ui: companion app %s: %s\n", n.c_str(), why.c_str());
		}
		return r;
	}

	bool takes(const Def& d, const std::string& system, const std::string& rom, int timeoutMs)
	{
		if (std::find(d.systems.begin(), d.systems.end(), system) == d.systems.end()) return false;
		const pid_t pid = spawn(d, { "--takes", system, rom }, {}, "");
		if (pid < 0) return false;
		const int st = reap(pid, timeoutMs);
		if (st == -1)
		{
			fprintf(stderr, "banana-ui: companion app %s: no answer about this game in %d ms\n", d.id.c_str(), timeoutMs);
			::kill(-pid, SIGKILL);
			reap(pid, 1000);
			return false;
		}
		::kill(-pid, SIGKILL);	// (a script's: whatever it started and left)
		return WIFEXITED(st) && WEXITSTATUS(st) == 0;
	}

	bool find(const std::string& system, const std::string& rom, Def& out, const std::string& root)
	{
		for (auto& d : installed(root))
			if (takes(d, system, rom)) { out = d; return true; }
		return false;
	}

	// ---- the overlay's file ----

	bool OverlayFile::create(int w, int h, const std::string& p)
	{
		close();
		shm = bovl_create(p.c_str(), (uint32_t)w, (uint32_t)h, 3);
		if (shm) path = p;
		return shm != nullptr;
	}

	void OverlayFile::close()
	{
		if (!shm) return;
		bovl_unmap(shm);
		shm = nullptr;
		unlink(path.c_str());
	}

	// ---- the process ----

	bool App::start(const Def& d, const Env& env, const OverlayFile& ov, const std::string& log, int timeoutMs)
	{
		stop();
		child = spawn(d, {}, env, log);
		if (child < 0) { fprintf(stderr, "banana-ui: companion app %s: fork: %s\n", d.id.c_str(), strerror(errno)); return false; }
		const double from = monoMs();
		while (!ov.painting())
		{
			if (!running()) { fprintf(stderr, "banana-ui: companion app %s: ended as it started\n", d.id.c_str()); return false; }
			if (monoMs() - from > timeoutMs)
			{
				fprintf(stderr, "banana-ui: companion app %s: not up in %d ms\n", d.id.c_str(), timeoutMs);
				stop(200);
				return false;
			}
			usleep(2000);
		}
		fprintf(stderr, "banana-ui: companion app %s: up in %.0f ms\n", d.id.c_str(), monoMs() - from);
		return true;
	}

	bool App::running()
	{
		if (child <= 0) return false;
		int st = 0;
		const pid_t w = waitpid(child, &st, WNOHANG);
		if (w == 0 || (w < 0 && errno == EINTR)) return true;
		if (w == child)
		{
			fprintf(stderr, "banana-ui: companion app: ended (status %d)\n", st);
			::kill(-child, SIGKILL);	// (what it started, a script's program: nobody else would end it)
		}
		child = -1;
		return false;
	}

	void App::stop(int graceMs)
	{
		end(child, graceMs);
		child = -1;
	}

	// ---- RetroArch, for the app ----

	static const char READ[] = "READ_CORE_MEMORY ";
	static constexpr uint32_t PROBE = 0x02000000;	// (a Game Boy Advance's EWRAM; another system's core says it has no such address, which is an answer too)

	void Relay::close()
	{
		if (prod.shm) bcomp_detach(&prod);
		file.clear(); part.clear(); want.clear();
		other = probed = false;
		probeAt = -1e9;
		seq = 0;
	}

	// an emulator attached after all: the export is its own from here (not detached: that would mark it gone)
	void Relay::yield()
	{
		bcomp_unmap(prod.shm);
		prod.shm = nullptr;
		other = true;
		want.clear();
	}

	std::string Relay::requests(const bcomp_shm* s, double now)
	{
		if (!s || file.empty() || other) return "";
		if (!prod.shm)
		{
			if (bcomp_attached(s)) { other = true; return ""; }
			if (probed)
			{
				if (bcomp_attach(&prod, file.c_str()) != 0) { other = true; return ""; }
				bcomp_set_info(&prod, "", "", "RetroArch");
				bcomp_set_state(&prod, BCOMP_ST_RUNNING, 0);
				bcomp_publish(&prod);
				fprintf(stderr, "banana-ui: companion app: RetroArch's memory read for it\n");
			}
			else
			{
				if (now - probeAt < 1000) return "";
				probeAt = now;
				char b[48];
				snprintf(b, sizeof b, "%s%x 1\n", READ, PROBE);
				return b;
			}
		}
		if (prod.shm->pid != (uint32_t)getpid()) { yield(); return ""; }
		// (a set not answered yet: RetroArch is paused or busy, no more piled on it for 10 s - the app gives a set up after
		// one and asks again)
		if (!want.empty() && now - sentAt < 10000) return "";
		want.clear();
		const uint32_t q = __atomic_load_n(&prod.shm->req_seq, __ATOMIC_ACQUIRE);
		if (q == 0 || q == __atomic_load_n(&prod.shm->ack_seq, __ATOMIC_ACQUIRE)) return "";
		const uint32_t n = std::min<uint32_t>(prod.shm->req_count, BCOMP_MAX_REQ);
		std::vector<bcomp_range> w(prod.shm->req, prod.shm->req + n);
		__atomic_thread_fence(__ATOMIC_ACQUIRE);
		if (__atomic_load_n(&prod.shm->req_seq, __ATOMIC_ACQUIRE) != q) return "";	// (being written: the next turn)
		uint64_t total = 0;
		for (auto& r : w) total += r.len;
		seq = q;
		if (!n || total > BCOMP_DATA_SIZE)
		{
			for (uint32_t i = 0; i < n; i++) prod.shm->status[i] = BCOMP_TOOBIG;
			__atomic_store_n(&prod.shm->ack_seq, seq, __ATOMIC_RELEASE);
			return "";
		}
		want = std::move(w);
		status.assign(n, BCOMP_UNMAPPED);
		data.assign((size_t)total, 0);
		at = dataAt = 0;
		sentAt = now;
		std::string out;
		char b[64];
		for (auto& r : want) { snprintf(b, sizeof b, "%s%x %u\n", READ, r.addr, r.len); out += b; }
		return out;
	}

	void Relay::feed(const char* d, size_t n)
	{
		if (other) return;
		part.append(d, n);
		size_t from = 0;
		for (size_t nl; (nl = part.find('\n', from)) != std::string::npos; from = nl + 1) line(part.substr(from, nl - from));
		part.erase(0, from);
		if (part.size() > BCOMP_DATA_SIZE * 3 + 64) part.clear();	// (not lines at all: a whole set's bytes in one take " xx" each)
	}

	void Relay::line(const std::string& l)
	{
		if (l.compare(0, sizeof READ - 1, READ) != 0) return;
		const char* p = l.c_str() + sizeof READ - 1;
		char* e;
		const uint32_t addr = (uint32_t)strtoul(p, &e, 16);
		if (e == p) return;
		p = e;
		while (*p == ' ') p++;
		const bool none = *p == '-' || !*p;
		// "no memory map defined": the core isn't up yet, asked again. "no descriptor for address": it is, and has its map
		if (!prod.shm) { if (addr == PROBE && (!none || l.find("no descriptor") != std::string::npos)) probed = true; return; }
		if (at >= want.size() || want[at].addr != addr) return;	// (an answer to a set given up)
		const uint32_t len = want[at].len;
		uint32_t got = 0;
		if (!none)
			for (; got < len; got++)
			{
				const unsigned long v = strtoul(p, &e, 16);
				if (e == p) break;
				data[dataAt + got] = (uint8_t)v;
				p = e;
			}
		status[at] = got == len ? BCOMP_OK : got ? BCOMP_PARTIAL : BCOMP_UNMAPPED;
		dataAt += len;
		if (++at < want.size()) return;
		// the whole set, unless the app has given it up for another
		if (prod.shm->pid != (uint32_t)getpid()) { yield(); return; }
		if (__atomic_load_n(&prod.shm->req_seq, __ATOMIC_ACQUIRE) == seq)
		{
			if (!data.empty()) memcpy((uint8_t*)prod.shm + BCOMP_DATA_OFF, data.data(), data.size());
			memcpy(prod.shm->status, status.data(), status.size() * sizeof status[0]);
			prod.shm->ack_frame = 0;
			__atomic_store_n(&prod.shm->ack_seq, seq, __ATOMIC_RELEASE);
		}
		want.clear();
	}

	// ---- the picture on the panel ----

	bool Panel::open(rnds::Backend* b, int scr, int w, int h, const std::string& path)
	{
		close();
		if (bovl_attach(path.c_str(), &shm) != 0) { shm = nullptr; return false; }
		if ((int)shm->width != w || (int)shm->height != h) { bovl_unmap(shm); shm = nullptr; return false; }
		be = b; screen = scr; W = w; H = h;
		cols = (W + CELL - 1) / CELL;
		rows = (H + CELL - 1) / CELL;
		cells.assign((size_t)cols * rows, nullptr);
		stale.assign(cells.size(), 1);
		pic.assign((size_t)W * H, 0);
		dead = have = wantOpen = false;
		frame = 0; frames = 0; iconSeq = 0;
		pressed = false; badgeSeen = 0;
		bovl_presenter_ready(shm, 1);
		setOpen(true);
		return true;
	}

	void Panel::close()
	{
		if (shm) bovl_detach(shm);
		shm = nullptr;
		cells.clear(); stale.clear();
		pic.clear(); pic.shrink_to_fit();
		icon.reset();
		have = wantOpen = false;
	}

	void Panel::setOpen(bool on)
	{
		if (!active() || on == wantOpen) return;
		if (!on && pressed) push(BOVL_TOUCH_UP, pressX, pressY, 0);	// (closed under a finger: the app would hold it down for good)
		wantOpen = on;
		have = false;	// (a picture made for this opening is waited for: the last one's may be from another page or time)
		bovl_set_open(shm, on ? 1 : 0);
		busyAt = monoMs();
	}

	bool Panel::update(double)
	{
		if (!active()) return false;
		const bool was = pagesShown();
		uint32_t asked = 0;
		if (bovl_take_request(shm, &asked)) setOpen(asked != 0);
		bool changed = false;
		bovl_slot h;
		const int k = wantOpen ? bovl_claim(shm, frame, &h) : -1;
		if (k >= 0)
		{
			const bovl_rect c = bovl_changed(shm, frame, h.frame);
			const uint16_t* src = bovl_pixels(shm, (uint32_t)k);
			const size_t stride = shm->stride / 2;
			const int x0 = std::max(0, c.x), y0 = std::max(0, c.y), x1 = std::min(W, c.x + c.w), y1 = std::min(H, c.y + c.h);
			if (x0 < x1)
				for (int y = y0; y < y1; y++) memcpy(&pic[(size_t)y * W + x0], src + (size_t)y * stride + x0, (size_t)(x1 - x0) * 2);
			bovl_release(shm);
			if (x0 < x1 && y0 < y1)
				for (int cy = y0 / CELL; cy <= (y1 - 1) / CELL; cy++)
					for (int cx = x0 / CELL; cx <= (x1 - 1) / CELL; cx++) stale[(size_t)cy * cols + cx] = 1;
			frame = h.frame;
			frames++;
			if (h.open_seq == bovl_open_seq(shm)) have = true;
			busyAt = monoMs();
			changed = have;
		}
		const int b = badge();
		if (b != badgeSeen) { badgeSeen = b; if (!pagesShown()) changed = true; }	// (the icon on the menu)
		return changed || was != pagesShown();
	}

	void Panel::draw()
	{
		if (!pagesShown()) return;
		for (int cy = 0; cy < rows; cy++)
			for (int cx = 0; cx < cols; cx++)
			{
				const size_t i = (size_t)cy * cols + cx;
				const int x = cx * CELL, y = cy * CELL, w = std::min(CELL, W - x), h = std::min(CELL, H - y);
				if (stale[i] || !cells[i])
				{
					rnds::Bitmap b;
					b.w = w; b.h = h;
					b.px.resize((size_t)w * h * 4);
					uint8_t* d = b.px.data();
					for (int r = 0; r < h; r++)
					{
						const uint16_t* s = &pic[(size_t)(y + r) * W + x];
						for (int c = 0; c < w; c++, d += 4)
						{
							const uint32_t p = s[c], R = p >> 11, G = p >> 5 & 63, B = p & 31;
							d[0] = (uint8_t)(R << 3 | R >> 2);
							d[1] = (uint8_t)(G << 2 | G >> 4);
							d[2] = (uint8_t)(B << 3 | B >> 2);
							d[3] = 255;
						}
					}
					cells[i] = be->upload(b, false);
					stale[i] = 0;
				}
				be->draw(cells[i], (float)x, (float)y, (float)w, (float)h, rnds::Color(1, 1, 1, 1));
			}
	}

	void Panel::push(uint32_t type, int x, int y, double)
	{
		if (!pagesShown()) return;
		const double t = monoMs();	// (the format's clock)
		pressed = type != BOVL_TOUCH_UP;
		pressX = std::max(0, std::min(W - 1, x));
		pressY = std::max(0, std::min(H - 1, y));
		bovl_touch_push(shm, type, pressX, pressY, (uint32_t)(uint64_t)t);
		busyAt = t;
	}

	void Panel::touch(bool down, int x, int y, double now) { push(down ? BOVL_TOUCH_DOWN : BOVL_TOUCH_UP, x, y, now); }
	void Panel::touchMove(int x, int y, double now) { push(BOVL_TOUCH_MOVE, x, y, now); }

	int Panel::badge() const
	{
		if (!active()) return 0;
		if (!icon) { icon = std::make_unique<bovl_icon>(); icon->badge = 0; }
		bovl_icon_read(shm, &iconSeq, icon.get());
		return (int)icon->badge;
	}

	int Panel::wait(double) const { return !active() || !wantOpen ? 100 : monoMs() - busyAt < 1000 ? 6 : 33; }
}
