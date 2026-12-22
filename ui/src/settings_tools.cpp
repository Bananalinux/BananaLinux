// banana-ui: the Tools page (systems.conf's [tools], run = banana:tools): a calculator, a stopwatch and a timer, notes,
// a drawing book whose pages also play as a flipbook, and two small games; and Quick settings (X on Settings' groups).
// What they work out is tools.h's; this file draws, takes the buttons and touch, and keeps the files, all in
// banana/tools on the card: notes.txt (a line a note, "[x] " first once it is done: a computer reads it),
// drawing.bin (the book), scores.conf. A page saved as a picture goes to /data/screenshots, with the games' own.
#include "settings.h"
#include "settings_draw.h"
#include "fileops.h"
#include "tools.h"
#include "../third_party/stb_image_write.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <cerrno>
#include <ctime>
#include <fstream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h>

using rnds::Color;

namespace banana
{
	namespace
	{
		// a file made whole beside its place, on the card, then renamed over it: a power cut leaves the old one or the new
		bool putFile(const std::string& path, const std::string& bytes)
		{
			const std::string tmp = path + ".new";
			FILE* f = fopen(tmp.c_str(), "wb");
			if (!f) return false;
			bool ok = fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size() && fflush(f) == 0 && fsync(fileno(f)) == 0;
			ok = fclose(f) == 0 && ok;
			if (ok) ok = rename(tmp.c_str(), path.c_str()) == 0;
			if (!ok) unlink(tmp.c_str());
			return ok;
		}
		constexpr uint32_t INKS[tools::DRAW_COLOURS] = { 0xfffdf6, 0x22202a, 0xe5484d, 0xf0a020, 0x46a758, 0x3d8bff, 0x8e4ec6, 0x9c6b3f };
		constexpr float DX = 20, DY = 14, DK = 4;	// the drawing on the bottom panel: 150x90 cells of 4 px
		constexpr float SX = 20, SY = 16, SK = 20;	// Snake's field: 30x18 cells of 20 px
		constexpr float TX = 140, TY = 18, TK = 90;	// the sliding tiles
		constexpr float CX = 18, CY = 84, CW = 145, CH = 60, CPX = 153, CPY = 66;	// the calculator's keys
		constexpr size_t NOTES_MOST = 200, NOTES_READ = 5000;	// new ones here stop at the first; a file from a computer may hold more
	}

	struct Settings::Tools
	{
		enum View { MENU, CALC, CLOCK, NOTES, DRAW, SNAKE, SLIDE } view = MENU;
		Settings* ui = nullptr;
		std::string dir;
		int sel = 0;
		std::string message;
		// the calculator
		std::string line, last;
		int key = 13;
		bool answered = false;	// (a digit after = starts a new sum, an operator goes on with the answer)
		// the clocks
		tools::Watch watch;
		tools::Timer timer;
		bool onTimer = false;
		std::vector<double> laps;
		// the notes
		struct Note { std::string text; bool done = false; };
		std::vector<Note> notes;
		int nsel = 0, ntop = 0, editing = -1, armed = -1;
		bool notesKept = true;	// (false: a save that failed, so the list here is newer than the file)
		bool notesBig = false;	// (a file far too long to be this page's: shown in part, never written)
		// the drawing
		tools::Book book;
		bool bookRead = false, playing = false, stroke = false;
		int px = 0, py = 0;
		double nextPage = 0;
		int shown = 0;	// (the page the flipbook is on)
		// the games
		tools::Snake snake;
		tools::Slide slide;
		bool running = false;
		double nextStep = 0;
		int bestSnake = 0, bestSlide = 0;

		static constexpr const char* NAMES[6] = { "Calculator", "Timers", "Notes", "Drawing", "Snake", "Sliding tiles" };
		static constexpr const char* ABOUT[6] = {
			"Sums with brackets and percent, by touch or with the buttons.",
			"A stopwatch with laps, and a timer that rings, also while you look through the menu. During a game it rings when the game ends. Both stand still while the handheld sleeps.",
			"Short notes and things to do, kept on the card in banana/tools/notes.txt.",
			"Twelve pages to draw on with the stylus. Play turns them as a flipbook.",
			"Eat, grow, and don't bite yourself.",
			"Put the numbers in order, 1 to 15." };

		bool made() { mkdir(ui->data.c_str(), 0755); return mkdir(dir.c_str(), 0755) == 0 || errno == EEXIST; }
		void say(const std::string& m) { if (ui->log) ui->log("tools: " + m); }
		// the time of this press or frame. (ui->now is the main loop's last look, up to a minute old after a quiet spell: a
		// stopwatch started on it had those seconds on it already. The headless script's own time is ui->now)
		double clock() const
		{
			if (ui->sync) return ui->now;
			return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
		}
		uint32_t seed() const { return ui->sync ? 7 : (uint32_t)time(nullptr) ^ (uint32_t)getpid() << 16; }

		// ---- files ----
		void readNotes()
		{
			// (each time the page opens: a computer may have changed the file since)
			if (!notesKept) return;
			notes.clear();
			notesBig = false;
			std::ifstream f(dir + "/notes.txt");
			for (std::string l; std::getline(f, l);)
			{
				if (!l.empty() && l.back() == '\r') l.pop_back();	// (edited on a computer)
				Note n;
				if (l.compare(0, 4, "[x] ") == 0) { n.done = true; l.erase(0, 4); }
				n.text = l;
				if (l.empty()) continue;
				if (notes.size() >= NOTES_READ) { notesBig = true; break; }
				notes.push_back(n);
			}
			nsel = std::min(nsel, (int)notes.size());
			ntop = std::max(0, std::min(ntop, nsel));
		}
		bool saveNotes()
		{
			if (notesBig) { message = "notes.txt is too long to change here: only its start is shown."; return false; }
			std::string s;
			for (auto& n : notes) s += (n.done ? "[x] " : "") + n.text + "\n";
			if (made() && putFile(dir + "/notes.txt", s)) return notesKept = true;
			notesKept = false;
			message = "The notes can't be kept: the card is full or can't be written.";
			return false;
		}
		void readBook()
		{
			// (each time too, unless the pages here are newer than the file)
			if (book.changed) return;
			bookRead = true;
			std::ifstream f(dir + "/drawing.bin", std::ios::binary);
			std::stringstream s;
			s << f.rdbuf();
			// (a file of another kind is kept beside the new one, never written over)
			if (f && s.str() == book.bytes()) return;	// (as it was left: Undo still has its strokes)
			const int page = book.page, colour = book.colour, size = book.size;
			book = tools::Book();
			book.page = page; book.colour = colour; book.size = size;
			if (f && !book.load(s.str())) rename((dir + "/drawing.bin").c_str(), (dir + "/drawing.unread.bin").c_str());
		}
		void saveBook()
		{
			if (!book.changed) return;
			if (made() && putFile(dir + "/drawing.bin", book.bytes())) { book.changed = false; told = false; say("drawing kept"); }
			else message = "The drawing can't be kept: the card is full or can't be written.";
		}
		void best(const char* k, int v) { if (made()) setConfValue(dir + "/scores.conf", k, std::to_string(v)); }

		void savePicture()
		{
			// (four times its size: a picture to look at on a phone)
			constexpr int K = 4, w = tools::DRAW_W * K, h = tools::DRAW_H * K;
			std::vector<uint8_t> rgb((size_t)w * h * 3);
			for (int y = 0; y < h; y++)
				for (int x = 0; x < w; x++)
				{
					const uint32_t c = INKS[book.now()[y / K * tools::DRAW_W + x / K]];
					uint8_t* p = &rgb[((size_t)y * w + x) * 3];
					p[0] = c >> 16; p[1] = c >> 8; p[2] = c;
				}
			const std::string to = ui->data.substr(0, ui->data.find_last_of('/')) + "/screenshots";
			mkdir(to.c_str(), 0755);
			std::string path;
			for (int i = 1; i < 10000; i++) { path = to + "/Drawing " + std::to_string(i) + ".png"; if (access(path.c_str(), F_OK) != 0) break; }
			const bool ok = stbi_write_png((path + ".new").c_str(), w, h, 3, rgb.data(), w * 3) && rename((path + ".new").c_str(), path.c_str()) == 0;
			if (!ok) unlink((path + ".new").c_str());
			message = ok ? "Saved in screenshots: " + files::baseName(path) : "The picture can't be saved: the card is full or can't be written.";
			say(message);
		}

		// ---- the page's opening and closing ----
		void open(View v)
		{
			view = v;
			message.clear();
			armed = -1;
			if (v == NOTES) readNotes();
			if (v == DRAW) readBook();
			if (v == SNAKE) { bestSnake = atoi(getConfValue(dir + "/scores.conf", "snake", "0").c_str()); snake.start(seed()); running = false; }
			if (v == SLIDE) { bestSlide = atoi(getConfValue(dir + "/scores.conf", "tiles", "0").c_str()); if (slide.at[1] == slide.at[2] || slide.done()) slide.start(seed()); }
			if (v != MENU) say(std::string("open ") + NAMES[v - 1]);
		}
		// (a drawing left alone for a few seconds goes to the card: a flat battery then takes a stroke, not a page)
		double keepAt = 0;
		bool told = false;	// (that it couldn't: B goes back the second time, the pages kept here and tried again)
		void leave() { playing = running = stroke = false; if (bookRead) saveBook(); }

		// ---- the calculator ----
		static constexpr const char* KEYS = "C()<789/456*123-0.=+";
		void calcKey(int k)
		{
			const char c = KEYS[k];
			message.clear();
			if (c == 'C') { line.clear(); last.clear(); }
			else if (c == '<') { if (answered) line.clear(); else if (!line.empty()) line.pop_back(); }
			else if (c == '=')
			{
				double v = 0;
				if (line.empty()) return;
				if (!tools::Calc::eval(line, v)) { message = "That sum doesn't work out."; answered = false; return; }
				last = line + " =";
				line = tools::Calc::show(v);
				say("calculator: " + last + " " + line);
				answered = true;
				return;
			}
			else
			{
				if (answered && (isdigit((unsigned char)c) || c == '.' || c == '(')) line.clear();
				// (an answer like 1e+20 is no line to go on typing at)
				if (answered && line.find('e') != std::string::npos) line.clear();
				tools::Calc::type(line, c);
			}
			answered = false;
		}
		Result pressCalc(Key k)
		{
			switch (k)
			{
			case Key::LEFT: key = key / 4 * 4 + (key + 3) % 4; return MOVED;
			case Key::RIGHT: key = key / 4 * 4 + (key + 1) % 4; return MOVED;
			case Key::UP: key = (key + 16) % 20; return MOVED;
			case Key::DOWN: key = (key + 4) % 20; return MOVED;
			case Key::A: calcKey(key); return ACTED;
			case Key::X: calcKey(3); return ACTED;
			case Key::Y: message.clear(); answered = false; tools::Calc::type(line, '%'); return ACTED;
			case Key::START: calcKey(18); return ACTED;
			default: return NONE;
			}
		}

		// ---- the clocks ----
		Result pressClock(Key k)
		{
			const double now = clock();
			switch (k)
			{
			case Key::L: case Key::R: onTimer = !onTimer; return MOVED;
			case Key::A:
				if (!onTimer) { if (watch.on) watch.stop(now); else watch.start(now); }
				else if (timer.w.on) timer.w.stop(now);
				else { if (timer.left(now) <= 0) timer.w.reset(); timer.w.start(now); }
				return ACTED;
			case Key::X:
				if (onTimer) { timer.w.reset(); return ACTED; }
				if (watch.on) { laps.push_back(watch.value(now)); if (laps.size() > 99) laps.erase(laps.begin()); }
				else { watch.reset(); laps.clear(); }
				return ACTED;
			case Key::LEFT: case Key::RIGHT: case Key::UP: case Key::DOWN:
				if (!onTimer || !timer.fresh()) return NONE;
				timer.set(timer.minutes + (k == Key::LEFT ? -1 : k == Key::RIGHT ? 1 : k == Key::UP ? 10 : -10));
				return MOVED;
			default: return NONE;
			}
		}

		// ---- the notes: the first row makes one ----
		Result pressNotes(Key k)
		{
			const int n = (int)notes.size() + 1;
			const int was = armed;
			if (k != Key::X) armed = -1;
			auto show = [&] { ntop = std::max(0, std::min(ntop, n - ROWS)); if (nsel < ntop) ntop = nsel; if (nsel >= ntop + ROWS) ntop = nsel - ROWS + 1; };
			switch (k)
			{
			case Key::UP: nsel = (nsel + n - 1) % n; show(); message.clear(); return MOVED;
			case Key::DOWN: nsel = (nsel + 1) % n; show(); message.clear(); return MOVED;
			case Key::L: nsel = std::max(0, nsel - ROWS); show(); return MOVED;
			case Key::R: nsel = std::min(n - 1, nsel + ROWS); show(); return MOVED;
			case Key::A:
				if (nsel == 0 && notes.size() >= NOTES_MOST) { message = "There are 200 notes or more: delete one first."; return MOVED; }
				if (notesBig) { saveNotes(); return MOVED; }
				editing = nsel - 1;
				ui->startEntry(ENTRY_NOTE, editing < 0 ? "New note" : "Change the note", "Kept on the card", TOOLS, editing < 0 ? "" : notes[editing].text);
				ui->entryHelp = "A types the key, B deletes, X capitals, L symbols, Y a space, START when it is typed. Kept in banana/tools/notes.txt on the card.";
				return MOVED;
			case Key::Y:
				if (nsel == 0) return NONE;
				if (notesBig) { saveNotes(); return MOVED; }
				notes[nsel - 1].done = !notes[nsel - 1].done;
				saveNotes();
				return ACTED;
			case Key::X:
				if (nsel == 0) return NONE;
				if (notesBig) { saveNotes(); return MOVED; }
				if (was != nsel) { armed = nsel; message = "X again deletes this note."; return MOVED; }
				notes.erase(notes.begin() + nsel - 1);
				armed = -1;
				message.clear();
				nsel = std::min(nsel, (int)notes.size());
				ntop = std::max(0, std::min(ntop, (int)notes.size() + 1 - ROWS));
				saveNotes();
				return ACTED;
			default: return NONE;
			}
		}
		void typed(const std::string& t)
		{
			if (editing < 0) { if (t.empty()) return; notes.insert(notes.begin(), Note{ t, false }); nsel = 1; ntop = 0; }
			else if (t.empty()) return;	// (nothing left of it: as it was; X deletes)
			else if (editing < (int)notes.size()) notes[editing].text = t;
			saveNotes();
			say("notes: " + std::to_string(notes.size()));
		}

		// ---- the drawing ----
		void play(bool on)
		{
			playing = on;
			shown = 0;
			nextPage = clock() + 250;
		}
		Result pressDraw(Key k)
		{
			if (playing && k != Key::X) { play(false); return MOVED; }
			message.clear();
			stroke = false;
			switch (k)
			{
			case Key::LEFT: book.colour = (book.colour + tools::DRAW_COLOURS - 1) % tools::DRAW_COLOURS; return MOVED;
			case Key::RIGHT: book.colour = (book.colour + 1) % tools::DRAW_COLOURS; return MOVED;
			case Key::UP: book.size = std::min(3, book.size + 1); return MOVED;
			case Key::DOWN: book.size = std::max(1, book.size - 1); return MOVED;
			case Key::L: case Key::R:
				saveBook();
				book.page = (book.page + (k == Key::R ? 1 : tools::DRAW_PAGES - 1)) % tools::DRAW_PAGES;
				return MOVED;
			case Key::X:
				if (!playing && book.used() < 2) { message = "Draw on two pages or more, then play them."; return MOVED; }
				play(!playing);
				return MOVED;
			case Key::Y: return book.undo() ? ACTED : NONE;
			case Key::A:
				if (book.page == 0) return NONE;
				// (the page before, to change a little: a flipbook's next picture)
				if (!book.empty(book.page)) { message = "This page has a drawing. START clears it."; return MOVED; }
				book.remember();
				book.now() = book.pages[book.page - 1];
				book.changed = true;
				return ACTED;
			case Key::START:
				if (book.empty(book.page)) return NONE;
				book.remember();
				book.now() = tools::Book::blank();
				book.changed = true;
				message = "The page is empty. Y brings it back.";
				return ACTED;
			case Key::SELECT: savePicture(); return ACTED;
			default: return NONE;
			}
		}
		void pen(float cx, float cy, bool first)
		{
			const int x = (int)std::floor((cx - DX) / DK), y = (int)std::floor((cy - DY) / DK);
			if (first) { book.remember(); book.dot(x, y); }
			else book.line(px, py, x, y);
			px = x; py = y;
		}

		// ---- the games ----
		Result pressSnake(Key k)
		{
			const bool dir4 = k == Key::LEFT || k == Key::RIGHT || k == Key::UP || k == Key::DOWN;
			if (snake.over) { if (k != Key::A) return NONE; snake.start(seed()); running = true; nextStep = clock() + snake.pace(); return ACTED; }
			if (k == Key::A || (dir4 && !running)) { running = k == Key::A ? !running : true; nextStep = clock() + snake.pace(); if (k == Key::A) return ACTED; }
			if (!dir4) return NONE;
			snake.turn((k == Key::RIGHT) - (k == Key::LEFT), (k == Key::DOWN) - (k == Key::UP));
			return MOVED;
		}
		void slid()
		{
			if (!slide.done()) return;
			message = "Done in " + std::to_string(slide.moves) + " moves. X shuffles them again.";
			if (bestSlide == 0 || slide.moves < bestSlide) best("tiles", bestSlide = slide.moves);
		}
		Result pressSlide(Key k)
		{
			if (k == Key::X) { slide.start(seed() + (uint32_t)clock()); message.clear(); return ACTED; }
			if (k != Key::LEFT && k != Key::RIGHT && k != Key::UP && k != Key::DOWN) return NONE;
			if (slide.done() || !slide.move((k == Key::RIGHT) - (k == Key::LEFT), (k == Key::DOWN) - (k == Key::UP))) return NONE;
			slid();
			return ACTED;
		}

		Result press(Key k)
		{
			if (view == MENU)
			{
				switch (k)
				{
				case Key::UP: sel = (sel + 3) % 6; return MOVED;
				case Key::DOWN: sel = (sel + 3) % 6; return MOVED;
				case Key::LEFT: case Key::L: sel = (sel + 5) % 6; return MOVED;
				case Key::RIGHT: case Key::R: sel = (sel + 1) % 6; return MOVED;
				case Key::A: open((View)(sel + 1)); return ACTED;
				case Key::B: case Key::START: ui->close(); return CLOSED;
				default: return NONE;
				}
			}
			if (k == Key::B)
			{
				leave();
				// (a drawing the card wouldn't take: still here, and said)
				if (view == DRAW && book.changed && !told) { told = true; return MOVED; }
				open(MENU);
				return MOVED;
			}
			switch (view)
			{
			case CALC: return pressCalc(k);
			case CLOCK: return pressClock(k);
			case NOTES: return pressNotes(k);
			case DRAW: return pressDraw(k);
			case SNAKE: return pressSnake(k);
			case SLIDE: return pressSlide(k);
			default: return NONE;
			}
		}

		std::vector<Chip> chips() const
		{
			switch (view)
			{
			case MENU: return { { Key::B, "B", "Close" }, { Key::A, "A", "Open", true } };
			case CALC: return { { Key::B, "B", "Back" }, { Key::X, "X", "Delete" }, { Key::Y, "Y", "%" }, { Key::START, "START", "=", true } };
			case CLOCK:
			{
				const bool on = onTimer ? timer.w.on : watch.on;
				return { { Key::B, "B", "Back" }, { Key::R, "L / R", onTimer ? "Stopwatch" : "Timer" }, { Key::X, "X", !onTimer && on ? "Lap" : "Reset" },
					{ Key::A, "A", on ? "Stop" : "Start", true } };
			}
			case NOTES:
				if (nsel == 0) return { { Key::B, "B", "Back" }, { Key::A, "A", "Write", true } };
				return { { Key::B, "B", "Back" }, { Key::X, "X", armed == nsel ? "Delete" : "Delete..." }, { Key::Y, "Y", notes[nsel - 1].done ? "Not done" : "Done" }, { Key::A, "A", "Change", true } };
			case DRAW: return { { Key::B, "B", "Back" }, { Key::Y, "Y", "Undo" }, { Key::R, "R", "Page" }, { Key::X, "X", playing ? "Stop" : "Play", true } };
			case SNAKE: return { { Key::B, "B", "Back" }, { Key::A, "A", snake.over ? "Again" : running ? "Pause" : "Start", true } };
			case SLIDE: return { { Key::B, "B", "Back" }, { Key::X, "X", "Shuffle", true } };
			}
			return {};
		}

		// ---- touch: a tap when the finger is up, the pen as it moves ----
		bool down(float cx, float cy)
		{
			if (view != DRAW || playing || cx < DX || cy < DY || cx >= DX + tools::DRAW_W * DK || cy >= DY + tools::DRAW_H * DK) return false;
			message.clear();
			stroke = true;
			pen(cx, cy, true);
			return true;
		}
		bool moved(float cx, float cy) { if (!stroke) return false; pen(cx, cy, false); return true; }
		Result up(float cx, float cy)
		{
			const float dx = ui->downX, dy = ui->downY;
			if (stroke) { stroke = false; return MOVED; }
			if (dy >= 418 && dy <= 466) { Key k = ui->chipAt(chips(), dx); return k == Key::NONE ? NONE : press(k); }
			switch (view)
			{
			case MENU:
				for (int i = 0; i < 6; i++)
				{
					const float x = 18 + i % 3 * 204, y = 82 + i / 3 * 166;
					if (dx < x || dx > x + 196 || dy < y || dy > y + 158) continue;
					sel = i;
					return press(Key::A);
				}
				return NONE;
			case CALC:
			{
				const int c = (int)std::floor((dx - CX) / CPX), r = (int)std::floor((dy - CY) / CPY);
				if (dx < CX || dy < CY || c > 3 || r > 4 || dx - CX - c * CPX > CW || dy - CY - r * CPY > CH) return NONE;
				key = r * 4 + c;
				calcKey(key);
				return ACTED;
			}
			case CLOCK:
				if (onTimer && timer.fresh() && dy > 90 && dy < 260) return press(dx < 320 ? Key::LEFT : Key::RIGHT);
				return NONE;
			case NOTES:
				if (std::fabs(cy - dy) > 40) return press(cy < dy ? Key::R : Key::L);
				for (int r = 0; r < ROWS && ntop + r <= (int)notes.size(); r++)
				{
					const float y = 82 + r * 64;
					if (dy < y || dy > y + 56) continue;
					if (ntop + r != nsel) { nsel = ntop + r; armed = -1; message.clear(); return MOVED; }
					return press(Key::A);
				}
				return NONE;
			case DRAW:
				if (playing) return press(Key::B);
				if (dy > 378 && dy < 416) { const int c = (int)((dx - 20) / 75); if (dx >= 20 && c < tools::DRAW_COLOURS) { book.colour = c; return MOVED; } }
				return NONE;
			case SNAKE:
				// a swipe turns it
				if (std::fabs(cx - dx) < 24 && std::fabs(cy - dy) < 24) return press(Key::A);
				if (std::fabs(cx - dx) > std::fabs(cy - dy)) return press(cx > dx ? Key::RIGHT : Key::LEFT);
				return press(cy > dy ? Key::DOWN : Key::UP);
			case SLIDE:
			{
				const int c = (int)std::floor((dx - TX) / TK), r = (int)std::floor((dy - TY) / TK);
				if (c < 0 || r < 0 || c > 3 || r > 3 || slide.done() || !slide.tap(r * 4 + c)) return NONE;
				slid();
				return ACTED;
			}
			}
			return NONE;
		}

		// ---- time ----
		std::string drawn;	// the clock as last drawn
		std::string face() const
		{
			return onTimer ? tools::clockText(std::ceil(timer.left(clock()) / 1000) * 1000, false) : tools::clockText(watch.value(clock()), true);
		}
		bool update(double t)
		{
			if (view == CLOCK)
			{
				// (only when what is drawn changes, not at every pass of the menu's loop)
				const std::string now = face();
				const bool moved = now != drawn;
				drawn = now;
				return moved;
			}
			if (view == DRAW && book.changed && !stroke && !playing)
			{
				if (keepAt == 0) keepAt = t + 4000;
				else if (t >= keepAt) { saveBook(); keepAt = book.changed ? t + 30000 : 0; return !message.empty(); }
			}
			else keepAt = 0;
			if (view == DRAW && playing && t >= nextPage)
			{
				shown = (shown + 1) % std::max(1, book.used());
				nextPage = t + 250;
				return true;
			}
			if (view == SNAKE && running && !snake.over && t >= nextStep)
			{
				snake.step();
				// (a frame that came late isn't made up for: no jump)
				nextStep = t + snake.pace();
				if (snake.over)
				{
					running = false;
					say("snake: " + std::to_string(snake.score));
					if (snake.score > bestSnake) best("snake", bestSnake = snake.score);
				}
				return true;
			}
			return false;
		}
		int wake(double t) const
		{
			// (to the next tenth, or the next second)
			if (view == CLOCK && !onTimer && watch.on) return 101 - (int)std::fmod(watch.value(clock()), 100.0);
			if (view == CLOCK && onTimer && timer.w.on) return 1 + (int)std::fmod(timer.left(clock()), 1000.0);
			if (view == DRAW && playing) return std::max(0, (int)std::ceil(nextPage - t));
			if (view == DRAW && book.changed && !stroke) return keepAt == 0 ? 0 : std::max(0, (int)std::ceil(keepAt - t));
			if (view == SNAKE && running && !snake.over) return std::max(0, (int)std::ceil(nextStep - t));
			return -1;
		}

		// ---- drawing it ----
		void rect(float x, float y, float w, float h, const Color& c)
		{
			const float x0 = std::round(ui->X(x)), y0 = std::round(ui->X(y));
			ui->be->fill(x0, y0, std::round(ui->X(x + w)) - x0, std::round(ui->X(y + h)) - y0, c);
		}
		void centred(const std::string& t, float size, float cx, float y, const Color& c)
		{
			ui->text(t, true, size, cx - ui->text(t, true, size, 0, 0, c, false, 0, true) / 2, y, c);
		}
		void page(int p, float x, float y, float k)
		{
			rnds::Bitmap b;
			b.w = tools::DRAW_W; b.h = tools::DRAW_H;
			b.px.resize((size_t)b.w * b.h * 4);
			for (size_t i = 0; i < book.pages[p].size(); i++)
			{
				const uint32_t c = INKS[book.pages[p][i]];
				uint8_t* q = &b.px[i * 4];
				q[0] = c >> 16; q[1] = c >> 8; q[2] = c; q[3] = 255;
			}
			ui->be->draw(ui->be->upload(b, false), std::round(ui->X(x)), std::round(ui->X(y)), std::round(ui->X(b.w * k)), std::round(ui->X(b.h * k)), Color(1, 1, 1, 1));
		}
		void render()
		{
			const SPal p = pal(ui->light);
			const double now = clock();
			const int at = view == MENU ? sel : view - 1;
			Settings& u = *ui;
			// ---- top: which tool, and what it has to show ----
			u.beginScreen(0);
			u.box("screen", false, 0, 0, 640, 480);
			u.box("hero", false, 18, 20, 604, 436);
			u.icon("tools", 50, HEAD_ICON_Y, 3);
			u.text("Tools", true, 17, 170, HEAD_SECTION_Y, p.muted, true, 1.4f);
			u.textFit(NAMES[at], true, 30, 170, HEAD_LABEL_Y, 420, p.ink, true);
			switch (view)
			{
			case CALC:
			{
				AsNamed named(u);
				u.textFit(last, true, 22, 50, 190, 540, p.muted, false, true);
				u.textFit(line.empty() ? "0" : line, true, 46, 50, 240, 540, p.ink, false, true);
				break;
			}
			case CLOCK:
			{
				AsNamed named(u);
				centred(face(), 64, 320, 190, p.ink);
				// the last laps, each its own time
				for (int i = 0; !onTimer && i < 4 && i < (int)laps.size(); i++)
				{
					const int l = (int)laps.size() - 1 - i;
					centred(std::to_string(l + 1) + "   " + tools::clockText(laps[l] - (l ? laps[l - 1] : 0), true), 22, 320, 290 + i * 32, i ? p.muted : p.ink);
				}
				break;
			}
			case NOTES:
			{
				if (nsel == 0) { u.wrapped(ABOUT[at], 20, HELP_X, HELP_TOP, HELP_W, 8, p.muted); break; }
				AsNamed named(u);
				u.wrapped(notes[nsel - 1].text, 24, HELP_X, HELP_TOP, HELP_W, 7, notes[nsel - 1].done ? p.muted : p.ink);
				break;
			}
			case DRAW:
				if (playing) page(shown, 95, 152, 3);
				else
				{
					u.text("Page " + std::to_string(book.page + 1) + " of " + std::to_string(tools::DRAW_PAGES), true, 22, 170, HEAD_VALUE_Y, p.accent);
					u.wrapped("Draw with the stylus. LEFT and RIGHT: the colour. UP and DOWN: the pen. L and R: the page. A on an empty page copies the one before it. START clears the page, SELECT saves it as a picture.",
						20, HELP_X, HELP_TOP, HELP_W, 8, p.muted);
				}
				break;
			case SNAKE:
				u.text("Score", true, 20, 50, 190, p.muted); u.text(std::to_string(snake.score), true, 46, 50, 216, p.ink);
				u.text("Best", true, 20, 340, 190, p.muted); u.text(std::to_string(bestSnake), true, 46, 340, 216, p.ink);
				u.wrapped(snake.over ? "The end. A starts again." : running ? "The d-pad or a swipe turns it. A stops for a while." : "The d-pad or a swipe turns it. A starts.", 20, 50, 310, 540, 4, p.muted);
				break;
			case SLIDE:
				u.text("Moves", true, 20, 50, 190, p.muted); u.text(std::to_string(slide.moves), true, 46, 50, 216, p.ink);
				u.text("Fewest", true, 20, 340, 190, p.muted); u.text(bestSlide ? std::to_string(bestSlide) : "-", true, 46, 340, 216, p.ink);
				if (message.empty()) u.wrapped("Tap a tile beside the gap, or push one with the d-pad.", 20, 50, 310, 540, 4, p.muted);
				break;
			default: u.wrapped(ABOUT[at], 20, HELP_X, HELP_TOP, HELP_W, 9, p.muted);
			}
			if (!message.empty()) u.wrapped(message, 20, HELP_X, 374, HELP_W, 3, p.accent);
			u.be->endScreen();

			// ---- bottom ----
			u.beginScreen(1);
			u.box("screen", false, 0, 0, 640, 480);
			auto title = [&](const std::string& t, const std::string& sub)
			{
				u.box("bubble", false, 18, 14, 604, 54);
				u.text(t, true, 22, 38, 28, p.ink);
				const float w = u.text(sub, true, 17, 0, 0, p.muted, false, 0, true);
				u.text(sub, true, 17, 602 - w, 31, p.muted);
			};
			switch (view)
			{
			case MENU:
				title("Tools", "Choose a tool");
				for (int i = 0; i < 6; i++)
				{
					const float x = 18 + i % 3 * 204, y = 82 + i / 3 * 166;
					const bool on = i == sel;
					u.box(on ? "pick" : "slot", on, x, y, 196, 158);
					glyph(i, x + 98, y + 28, on ? p.onPick : p.ink);
					const float w = std::min(176.0f, u.text(NAMES[i], true, 19, 0, 0, p.ink, false, 0, true));
					u.textFit(NAMES[i], true, 19, x + 98 - w / 2, y + 108, 176, on ? p.onPick : p.ink, on);
				}
				break;
			case CALC:
				u.box("bubble", false, 18, 14, 604, 54);
				{
					AsNamed named(u);
					u.textFit(line.empty() ? "0" : line, true, 26, 38, 26, 564, p.ink, false, true);
					static const char* const FACES[20] = { "C", "(", ")", "Del", "7", "8", "9", "\xC3\xB7", "4", "5", "6", "\xC3\x97", "1", "2", "3", "-", "0", ".", "=", "+" };
					for (int i = 0; i < 20; i++)
					{
						const float x = CX + i % 4 * CPX, y = CY + i / 4 * CPY;
						u.box(i == key ? "pick" : "slot", i == key, x, y, CW, CH);
						centred(FACES[i], 26, x + CW / 2, y + 15, i == key ? p.onPick : p.ink);
					}
				}
				break;
			case CLOCK:
				title(onTimer ? "Timer" : "Stopwatch", onTimer ? (timer.w.on ? "Running" : timer.fresh() ? "LEFT and RIGHT: a minute, UP and DOWN: ten" : "Stopped") : watch.on ? "Running" : "");
				u.box("slot", false, 18, 90, 604, 170);
				if (onTimer && timer.fresh()) { u.arrow(false, 60, 168, p.ink); u.arrow(true, 568, 168, p.ink); }
				{
					AsNamed named(u);
					centred(onTimer ? tools::clockText(std::ceil(timer.left(now) / 1000) * 1000, false) : tools::clockText(watch.value(now), false), 64, 320, 140, p.ink);
				}
				if (onTimer)
				{
					rect(18, 290, 604, 20, p.line);
					rect(18, 290, 604 * (float)(timer.left(now) / (timer.minutes * 60000.0)), 20, p.accent);
				}
				break;
			case NOTES:
			{
				char n[32];
				snprintf(n, sizeof n, "%d / %d", nsel, (int)notes.size());
				title("Notes", notes.empty() ? "" : n);
				for (int r = 0; r < ROWS && ntop + r <= (int)notes.size(); r++)
				{
					const int i = ntop + r;
					const bool on = i == nsel;
					const float y = 82 + r * 64;
					u.box(on ? "pick" : "slot", on, 18, y, 604, 56);
					if (i == 0) { u.text("New note", true, 21, 40, y + 16, on ? p.onPick : p.ink); continue; }
					const Color c = on ? p.onPick : notes[i - 1].done ? p.muted : p.ink;
					rect(40, y + 20, 16, 2, c); rect(40, y + 34, 16, 2, c); rect(40, y + 20, 2, 16, c); rect(54, y + 20, 2, 16, c);
					if (notes[i - 1].done) rect(44, y + 24, 8, 8, c);
					AsNamed named(u);
					u.textFit(notes[i - 1].text, true, 21, 72, y + 16, 530, c, on);
				}
				break;
			}
			case DRAW:
				page(playing ? shown : book.page, DX, DY, DK);
				for (int c = 0; c < tools::DRAW_COLOURS; c++)
				{
					const float x = 20 + c * 75;
					if (c == book.colour) rect(x, 378, 72, 36, p.accent);
					rect(x + 3, 381, 66, 30, Color::hex(INKS[c]));
					if (c == book.colour) { const float d = book.size * 5; rect(x + 36 - d / 2, 396 - d / 2, d, d, Color::hex(c == 0 || c == 3 ? 0x22202a : 0xffffff)); }
				}
				break;
			case SNAKE:
				rect(SX - 4, SY - 4, snake.W * SK + 8, snake.H * SK + 8, p.line);
				rect(SX, SY, snake.W * SK, snake.H * SK, p.screenBg);
				rect(SX + snake.food.first * SK + 4, SY + snake.food.second * SK + 4, 12, 12, Color::hex(0xe5484d));
				for (size_t i = snake.body.size(); i-- > 0;)
					rect(SX + snake.body[i].first * SK + 1, SY + snake.body[i].second * SK + 1, SK - 2, SK - 2, snake.over ? p.muted : i ? p.accent : p.ink);
				break;
			case SLIDE:
				for (int i = 0; i < 16; i++)
				{
					if (!slide.at[i]) continue;
					const float x = TX + i % 4 * TK, y = TY + i / 4 * TK;
					const bool home = slide.at[i] == i + 1;
					u.box(home ? "pick" : "slot", home, x, y, TK - 6, TK - 6);
					centred(std::to_string(slide.at[i]), 30, x + (TK - 6) / 2, y + 26, home ? p.onPick : p.ink);
				}
				break;
			}
			u.drawChips(chips());
			u.be->endScreen();
		}
		// a tool's sign, 16x16 cells of 4 px: sharp in every theme with no picture to load
		void glyph(int i, float cx, float y, const Color& c)
		{
			static const uint16_t G[6][16] = {
				{ 0x3ffc, 0x2004, 0x2ff4, 0x2ff4, 0x2004, 0x2db4, 0x2db4, 0x2004, 0x2db4, 0x2db4, 0x2004, 0x2db4, 0x2db4, 0x2004, 0x3ffc, 0 },
				{ 0x07e0, 0x0180, 0x0ff0, 0x300c, 0x2084, 0x4082, 0x4082, 0x4082, 0x40e2, 0x4002, 0x4002, 0x2004, 0x300c, 0x0ff0, 0, 0 },
				{ 0x3ff8, 0x2008, 0x2fe8, 0x2008, 0x2fe8, 0x2008, 0x2fe8, 0x2008, 0x2f08, 0x2008, 0x2038, 0x2030, 0x2020, 0x3fc0, 0, 0 },
				{ 0x000c, 0x001e, 0x003e, 0x007c, 0x00f8, 0x01f0, 0x03e0, 0x07c0, 0x0f80, 0x1f00, 0x1600, 0x2400, 0x3800, 0x3000, 0, 0 },
				{ 0, 0x7f00, 0x7f80, 0x0180, 0x0180, 0x7f86, 0xff06, 0xc000, 0xc000, 0xffc0, 0x7fe0, 0x0060, 0x0060, 0x1fe0, 0x1fc0, 0 },
				{ 0xf7bc, 0xf7bc, 0xf7bc, 0xf7bc, 0, 0xf7bc, 0xf7bc, 0xf7bc, 0xf7bc, 0, 0xf780, 0xf780, 0xf780, 0xf780, 0, 0 } };
			for (int r = 0; r < 16; r++)
				for (int b = 0; b < 16;)
				{
					if (!(G[i][r] >> (15 - b) & 1)) { b++; continue; }
					int n = 1;
					while (b + n < 16 && (G[i][r] >> (15 - b - n) & 1)) n++;
					rect(cx - 32 + b * 4, y + r * 4, n * 4, 4, c);
					b += n;
				}
		}
	};

	// ---- Settings' side ----------------------------------------------------------------------------------------------
	void Settings::openTools()
	{
		if (!tl) { tl = std::make_shared<Tools>(); tl->ui = this; tl->dir = data + "/tools"; }
		mOpen = true;
		page = TOOLS;
		tl->open(Tools::MENU);
	}
	void Settings::closeTools() { if (tl) { tl->leave(); tl->view = Tools::MENU; } }
	Settings::Result Settings::pressTools(Key k) { return tl ? tl->press(k) : NONE; }
	Settings::Result Settings::touchTools(float cx, float cy) { return tl ? tl->up(cx, cy) : NONE; }
	void Settings::renderTools() { if (tl) tl->render(); }
	bool Settings::updateTools(double t) { return tl && page == TOOLS && tl->update(t); }
	int Settings::toolsWake(double t) const
	{
		if (!tl) return -1;
		int w = mOpen && page == TOOLS ? tl->wake(t) : -1;
		if (tl->timer.w.on) { const int d = (int)std::ceil(tl->timer.left(t)); if (w < 0 || d < w) w = d; }
		return w;
	}
	bool Settings::timerRang(double t)
	{
		if (!tl || !tl->timer.due(t)) return false;
		tl->timer.w.reset();
		return true;
	}
	bool Settings::touchMove(float x, float y) { return mOpen && page == TOOLS && tl && tl->moved(x / s, y / s); }
	bool Settings::toolsTouchDown(float cx, float cy) { return page == TOOLS && tl && tl->down(cx, cy); }
	Settings::Result Settings::finishNote()
	{
		std::string t = pw;
		pw.clear();
		page = TOOLS;
		message.clear();
		const size_t a = t.find_first_not_of(' '), b = t.find_last_not_of(' ');
		if (tl) tl->typed(a == std::string::npos ? "" : t.substr(a, b - a + 1));
		return ACTED;
	}

	// ---- Quick settings: the rows most often wanted, from anywhere in the settings with X on the groups. They are the
	// pages' own rows (found by their keys), so what they do, keep and show is theirs -------------------------------------
	int Settings::quickItem(int row) const
	{
		static const char* const KEYS[] = { "", "top", "bottom", "wifi", "bluetooth" };	// ("": Volume, the one row of its kind)
		int n = 0;
		for (int q = 0; q < 5; q++)
			for (int i = 0; i < (int)items.size(); i++)
				if (q == 0 ? items[i].kind == Item::VOLUME : items[i].key == KEYS[q] && items[i].kind != Item::PAGE)
				{
					if (n++ == row) return i;
					break;
				}
		return -1;
	}
	void Settings::openQuick()
	{
		quickSel = 0;
		page = QUICK;
		message.clear();
		for (int r = 0; quickItem(r) >= 0; r++) load(items[quickItem(r)]);
	}
	Settings::Result Settings::pressQuick(Key k)
	{
		int n = 0;
		while (quickItem(n) >= 0) n++;
		if (k == Key::B || k == Key::X) { page = LIST; inGroups = true; message.clear(); return MOVED; }
		if (k == Key::START) { close(); return CLOSED; }
		if (!n) return NONE;
		if (k == Key::UP || k == Key::DOWN) { quickSel = (quickSel + (k == Key::UP ? n - 1 : 1)) % n; return MOVED; }
		if (k != Key::LEFT && k != Key::RIGHT && k != Key::A) return NONE;
		// (the row's own change, with the list's cursor on it: some look at the row they are on)
		const int was = sel;
		sel = quickItem(quickSel);
		const Result r = change(k == Key::LEFT ? -1 : 1);
		sel = std::min(was, (int)items.size() - 1);
		return r;
	}
	Settings::Result Settings::touchQuick(float cx, float cy)
	{
		(void)cx; (void)cy;
		if (downY >= 418 && downY <= 466) return pressQuick(downX < 320 ? Key::B : Key::A);
		for (int r = 0; quickItem(r) >= 0; r++)
		{
			const float y = 82 + r * 64;
			if (downY < y || downY > y + 56) continue;
			// (the first tap picks the row, as on every page; then the value's two halves are its arrows, not the name)
			if (r != quickSel) { quickSel = r; return MOVED; }
			return downX < 460 ? NONE : pressQuick(downX < 537 ? Key::LEFT : Key::RIGHT);
		}
		return NONE;
	}
	void Settings::renderQuick()
	{
		const SPal p = pal(light);
		const int cur = quickItem(quickSel);
		beginScreen(0);
		box("screen", false, 0, 0, 640, 480);
		box("hero", false, 18, 20, 604, 436);
		icon("gear", 50, HEAD_ICON_Y, 3);
		text("Quick settings", true, 17, 170, HEAD_SECTION_Y, p.muted, true, 1.4f);
		if (cur >= 0)
		{
			const Item& it = items[cur];
			textFit(it.label, true, 30, 170, HEAD_LABEL_Y, 420, p.ink, true);
			if (it.at < (int)it.names.size()) textFit(it.names[it.at], true, 22, 170, HEAD_VALUE_Y, 420, p.accent, true);
			helpText(helpOf(cur), HELP_TOP, HELP_BOTTOM, p.muted);
		}
		be->endScreen();
		beginScreen(1);
		box("screen", false, 0, 0, 640, 480);
		box("bubble", false, 18, 14, 604, 54);
		text("Quick settings", true, 22, 38, 28, p.ink);
		for (int r = 0; quickItem(r) >= 0; r++)
		{
			const Item& it = items[quickItem(r)];
			const bool on = r == quickSel;
			const float y = 82 + r * 64;
			const Color& c = on ? p.onPick : p.ink;
			box(on ? "pick" : "slot", on, 18, y, 604, 56);
			textFit(it.label, true, 21, 40, y + 16, 230, c, on);
			const std::string v = it.at < (int)it.names.size() ? it.names[it.at] : "";
			arrow(false, 480, y + 22, c);
			arrow(true, 594, y + 22, c);
			const float w = text(v, true, 20, 0, 0, c, false, 0, true);
			text(v, true, 20, 540 - w / 2, y + 17, c);
			if ((it.kind == Item::VOLUME || it.kind == Item::BRIGHTNESS) && it.names.size() > 1)
				drawSlider(290, y + 24, 155, it.at / (float)(it.names.size() - 1), on);
		}
		const float bw = faceWidth("B", "Back");
		face("B", "Back", 18, bw);
		const float aw = faceWidth("A", "Change");
		face("A", "Change", 622 - aw, aw);
		be->endScreen();
	}
}
