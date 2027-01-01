#include "sound.h"
#include "board.h"
#include "tune.h"
#include "../rnds/RndsUI.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#ifdef BANANA_ALSA
#include <alsa/asoundlib.h>
#include <sys/stat.h>
#endif

namespace banana
{
	// 16-bit PCM WAV only (what rnds/gen_sounds.py writes)
	static bool loadWav(const std::string& path, std::vector<int16_t>& pcm, int& rate, int& channels)
	{
		FILE* f = fopen(path.c_str(), "rb");
		if (!f) return false;
		std::vector<uint8_t> b;
		uint8_t buf[4096];
		size_t n;
		while ((n = fread(buf, 1, sizeof buf, f)) > 0) b.insert(b.end(), buf, buf + n);
		fclose(f);
		if (b.size() < 44 || memcmp(b.data(), "RIFF", 4) || memcmp(b.data() + 8, "WAVE", 4)) return false;
		size_t at = 12;
		int bits = 0;
		while (at + 8 <= b.size())
		{
			uint32_t len = b[at + 4] | (b[at + 5] << 8) | (b[at + 6] << 16) | ((uint32_t)b[at + 7] << 24);
			const uint8_t* c = b.data() + at + 8;
			if (!memcmp(b.data() + at, "fmt ", 4) && len >= 16)
			{
				if (len > b.size() - at - 8) return false;	// (a chunk that says more than the file holds)
				channels = c[2] | (c[3] << 8);
				rate = c[4] | (c[5] << 8) | (c[6] << 16) | ((uint32_t)c[7] << 24);
				bits = c[14] | (c[15] << 8);
			}
			else if (!memcmp(b.data() + at, "data", 4))
			{
				if (bits != 16 || channels < 1 || channels > 8 || rate < 8000 || rate > 192000) return false;
				len = (uint32_t)std::min<size_t>(len, b.size() - at - 8);
				pcm.resize(len / 2);
				memcpy(pcm.data(), c, pcm.size() * 2);
				return true;
			}
			// (any other chunk: one that says more than the file holds ends it. Added as it was, a LIST chunk of
			// 0xfffffff8 bytes wrapped the 32-bit sum back to where it stood: the menu read a theme's sounds for ever,
			// before its first frame, at every start)
			if (len > b.size() - at - 8) return false;
			at += 8 + (size_t)len + (len & 1);
		}
		return false;
	}

#ifdef BANANA_ALSA
	// The menu plays on the same device as the games, and the RG DS Plus's amplifier is a 48 kHz part: anything else
	// is resampled there by alsa-lib's linear converter (the image has no speexrate). Convert each clip once, here,
	// so the stream is always 48 kHz and no plug resampler is involved.
	static void to48k(std::vector<int16_t>& pcm, int& rate, int channels)
	{
		if (rate == 48000 || channels < 1 || pcm.size() / channels < 2) return;
		size_t frames = pcm.size() / channels, n = (size_t)((double)frames * 48000 / rate);
		std::vector<int16_t> out(n * channels);
		for (size_t i = 0; i < n; i++)
		{
			double x = (double)i * rate / 48000;
			size_t j = (size_t)x;
			double f = x - j;
			if (j + 1 >= frames) { j = frames - 2; f = 1; }
			for (int c = 0; c < channels; c++)
				out[i * channels + c] = (int16_t)(pcm[j * channels + c] + (pcm[(j + 1) * channels + c] - pcm[j * channels + c]) * f);
		}
		pcm.swap(out);
		rate = 48000;
	}
#endif

	Sound::Sound(const std::string& dir, const std::string& own)
	{
		reload(dir, own);
		th = std::thread([this] { run(); });
	}

	void Sound::reload(const std::string& dir, const std::string& home)
	{
		std::map<std::string, std::shared_ptr<const Clip>> got;
		auto load = [&](const std::string& path, const std::string& key)
		{
			auto c = std::make_shared<Clip>();
			if (!loadWav(path, c->pcm, c->rate, c->channels)) return false;
#ifdef BANANA_ALSA
			to48k(c->pcm, c->rate, c->channels);
#endif
			got[key] = c;
			return true;
		};
		for (const char* n : { "scroll", "select", "back", "fav", "ready", "insert", "notify" })
		{
			// the menu's own sound, for the intro and the outro ("base:"), whatever the theme
			load(dir + "/" + n + ".wav", std::string("base:") + n);
			// a theme's own sound for it (rnds::themeFiles; "off": none), else the menu's (one that doesn't load: the
			// menu's)
			auto own = rnds::themeFiles.sounds.find(n);
			if (own != rnds::themeFiles.sounds.end() && own->second == "off") continue;
			if (own != rnds::themeFiles.sounds.end() && load(own->second, n)) continue;
			if (!home.empty() && load(home + "/" + n + ".wav", n)) continue;
			auto base = got.find(std::string("base:") + n);
			if (base != got.end()) got[n] = base->second;
		}
		// the home menu's tiles; without a sound of their own, the nearest of the above
		static const char* const TILES[][2] = { { "pickup", "fav" }, { "drop", "select" }, { "folder", "select" } };
		for (auto& t : TILES)
			if (home.empty() || !load(home + "/" + t[0] + ".wav", t[0]))
				if (auto near = got.find(t[1]); near != got.end()) got[t[0]] = near->second;
		std::lock_guard<std::mutex> l(m);
		clips.swap(got);
	}

	Sound::~Sound()
	{
		{
			std::lock_guard<std::mutex> l(m);
			stop = true;
		}
		cv.notify_all();
		if (th.joinable()) th.join();
	}

	void Sound::play(const std::string& name, bool closeAfter)
	{
		if (!enabled) return;
		{
			std::lock_guard<std::mutex> l(m);
			auto it = clips.find(name);
			if (it == clips.end()) return;
			queued = it->second;
			closeAfterQueued = closeAfter;
			menuActive = !closeAfter;
			if (closeAfter) musicWanted = false;
		}
		cv.notify_all();
	}

	void Sound::music(const std::string& path, float level, bool wanted)
	{
		wanted = wanted && !path.empty();
		{
			std::lock_guard<std::mutex> l(m);
			if (musicWanted == wanted && musicLevel == level && musicPath == path) return;
			musicPath = path;
			musicLevel = level;
			musicWanted = wanted;
		}
		cv.notify_all();
	}

	void Sound::release(bool wait)
	{
		{
			std::lock_guard<std::mutex> l(m);
			closeNow = true;
			menuActive = false;
			musicWanted = false;
			queued.reset();
		}
		cv.notify_all();
		if (!wait) return;
		// Wait until the device is closed: the sound still playing, its tail and the amplifiers' stop take up to ~1.3 s
		// on the RG DS Plus. Given up on after 0.5 s, the game started into a busy device, and one that opens it only
		// once (PokeDaisy) stayed silent. 3 s bounds a device that never closes.
		for (int i = 0; i < 600; i++)
		{
			{
				std::lock_guard<std::mutex> l(m);
				if (!closeNow) return;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(5));
		}
	}

	void Sound::resume()
	{
		{
			std::lock_guard<std::mutex> l(m);
			menuActive = true;
		}
		cv.notify_all();
	}

	void Sound::run()
	{
#ifdef BANANA_ALSA
		// While the device is open the stream never stops: after a sound, silence follows, until QUIET with nothing to
		// play. The RG DS Plus's speaker amplifiers (aw88166) are started by their driver when the stream powers up,
		// and the first try fails because the I2S clock isn't running yet; the next try is ~0.4 s later and finds no
		// clock either if a short click has already ended, so an amplifier gave up for the whole time the device was
		// open (one speaker, or none). A running stream lets the retry find its clock. Writing 10 ms at a time also
		// lets a new sound cut the one playing (a held direction scrolls fast) within the 30 ms buffer.
		const auto QUIET = std::chrono::seconds(20);
		// The DDS loses short cues while its audio path starts. Keep it clocked between presses, and start it
		// during the return animation rather than on the first press after a game.
		const bool keepWarm = detectBoard() == "rgdds";
		snd_pcm_t* pcm = nullptr;
		int openRate = 0, openCh = 0;
		std::vector<int16_t> silence;
		bool mixing = false;	// the device was opened for the music (48 kHz stereo): every block is mixed below
		float level = 0;		// the music's gain now, on its way to what is wanted
		auto closeDev = [&] { if (pcm) { snd_pcm_drop(pcm); snd_pcm_close(pcm); pcm = nullptr; } mixing = false; level = 0; };
		// Where sound plays (speakers or headphones) is bananad's /run/banana/asound.conf, which it replaces when the
		// jack changes. alsa-lib reads its configuration once per process (a file it loaded through a hook, as
		// /etc/asound.conf is, isn't looked at again), so a change means: close, forget the configuration, open again.
		auto routeId = [] { struct stat st; return stat("/run/banana/asound.conf", &st) ? 0LL : (long long)st.st_ino * 1000003LL + st.st_mtim.tv_sec * 1000000000LL + st.st_mtim.tv_nsec; };
		long long routeLoaded = routeId();
		int routeCheck = 0;
		std::shared_ptr<const Clip> cur;
		size_t at = 0;			// cur's next frame
		// the sound cur cut in on, when cur is a launch's last cue (the cartridge's click): played on under it to its end
		// instead of cut off. A starts the launch with the "ready" chime (0.46 s) and the click comes ~140 ms later since
		// the insert plays 3x as fast (0.5.0): the chime was cut off after a third of it (QA #12)
		std::shared_ptr<const Clip> under;
		size_t underAt = 0;
		std::vector<int16_t> mixed;
		bool closeAfter = false;	// cur was a launch's last cue: the device closes once it has played out
		int tail = -1;			// then the 10 ms blocks of silence still to write before the close
		// (150 ms: ALSA's 30 ms buffer and what the speaker amplifiers keep after it, so the chime's end is heard; the
		// launch's own close cut it off, testers said)
		const int TAIL = 15;
		bool closing = false;	// release() asked while a sound played: the close once it has played out
		auto lastSound = std::chrono::steady_clock::now();
		// the music
		const int BLOCK = 480;
		Tune tune;
		std::string tuneFrom;		// the file tune has, or the one that didn't open
		auto retryAt = lastSound;	// the device didn't open, or was lost: the music tries again then
		std::vector<int16_t> tuned((size_t)BLOCK * 2);
		auto openDev = [&](int rate, int channels)
		{
			if (long long r = routeId(); r != routeLoaded) { snd_config_update_free_global(); routeLoaded = r; }
			int err = snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, 0);
			if (err < 0) { fprintf(stderr, "banana-ui: sound: open: %s\n", snd_strerror(err)); pcm = nullptr; return false; }
			err = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, channels, rate, 1, 30000);
			if (err < 0)
			{
				fprintf(stderr, "banana-ui: sound: parameters: %s\n", snd_strerror(err));
				snd_pcm_close(pcm); pcm = nullptr; return false;
			}
			openRate = rate; openCh = channels;
			silence.assign((size_t)(openRate / 100) * openCh, 0);
			return true;
		};
		for (;;)
		{
			std::shared_ptr<const Clip> next;
			std::string wantPath;
			float wantLevel = 0;	// 0: no music now
			bool wantActive;
			{
				std::unique_lock<std::mutex> l(m);
				if (!pcm)	// closed: nothing to do
				{
					auto due = [this] { return stop || closeNow || queued; };
					if (!cv.wait_until(l, retryAt, due)) cv.wait(l, [&] { return due() || musicWanted || (keepWarm && menuActive); });
				}
				if (stop) break;
				wantPath = musicPath;
				wantActive = menuActive;
				if (musicWanted) wantLevel = musicLevel;
				if (closeNow)	// a game is starting: the device closed, after the sound still playing (the chime)
				{
					if (pcm && (cur || under || tail > 0 || level > 0)) closing = true;
					else { closeDev(); cur = under = nullptr; tail = -1; closeAfter = closing = false; closeNow = false; continue; }
				}
				next = std::move(queued);
				if (next) { closeAfter = closeAfterQueued; tail = -1; }
			}
			if (!next && !cur && !under && tail == 0 && level <= 0)
			{
				closeDev();
				tail = -1;
				closeAfter = closing = false;
				std::lock_guard<std::mutex> l(m);
				closeNow = false;
				continue;
			}
			auto now = std::chrono::steady_clock::now();
			if ((keepWarm && wantActive && !pcm) ||
				(wantLevel > 0 && !next && !cur && !under && tail < 0 && !mixing))	// the music's own stream, or the DDS's idle stream
			{
				closeDev();
				mixing = openDev(48000, 2);
				if (!mixing) { retryAt = now + std::chrono::seconds(1); continue; }
			}
			if (level <= 0 && !cur && !under && tail < 0 && tuneFrom != wantPath)	// (between sounds: it reads the card)
			{
				tuneFrom = wantPath;
				if (wantPath.empty()) tune.close();
				else if (!tune.open(wantPath)) fprintf(stderr, "banana-ui: music: %s can't be played\n", wantPath.c_str());
			}
			if (next)
			{
				const Clip& c = *next;
				const bool fits = mixing ? c.rate == 48000 && c.channels <= 2 : openRate == c.rate && openCh == c.channels;
				// (only a launch's cue plays over the sound before it; any other cuts it, as a held direction's scroll must)
				bool keep = closeAfter && cur && pcm && fits;
				if (keep) { under = cur; underAt = at; }
				else under = nullptr;
				if (pcm && !fits) closeDev();
				if (!pcm && !openDev(c.rate, c.channels)) { retryAt = now + std::chrono::seconds(1); continue; }
				cur = std::move(next);
				at = 0;
				lastSound = now;
			}
			else if (!keepWarm && !cur && !under && level <= 0 && wantLevel <= 0 && now - lastSound >= QUIET) { closeDev(); continue; }
			// the jack changed while the stream runs (every 250 ms): the next sound opens where sound plays now
			if (++routeCheck >= 25) { routeCheck = 0; if (routeId() != routeLoaded) { closeDev(); cur = under = nullptr; tail = -1; continue; } }
			// the next 10 ms: the sound's, or silence
			const int16_t* p = silence.data();
			std::shared_ptr<const Clip> playing;	// keep the samples alive until snd_pcm_writei returns
			snd_pcm_sframes_t frames = (snd_pcm_sframes_t)(silence.size() / openCh);
			if (mixing)
			{
				// up in a second, down in a tenth of one; another tune: down first, then the new one
				const float to = tune.isOpen() && tuneFrom == wantPath ? wantLevel : 0, was = level;
				level = to > level ? std::min(to, level + 0.01f) : std::max(to, level - 0.1f);
				mixed.assign((size_t)BLOCK * 2, 0);
				if (was > 0 || level > 0)
				{
					tune.read(tuned.data(), BLOCK);
					for (int i = 0; i < BLOCK; i++)
					{
						const float g = was + (level - was) * i / BLOCK;
						mixed[i * 2] = (int16_t)(tuned[i * 2] * g);
						mixed[i * 2 + 1] = (int16_t)(tuned[i * 2 + 1] * g);
					}
					lastSound = now;
				}
				const float g = gain;
				const bool sounding = cur || under;
				auto add = [&](std::shared_ptr<const Clip>& c, size_t& a)
				{
					if (!c) return;
					const int ch = c->channels;
					const size_t total = c->pcm.size() / ch, k = std::min<size_t>(BLOCK, total - a);
					const int16_t* s = c->pcm.data() + a * ch;
					for (size_t i = 0; i < k * 2; i++)
						mixed[i] = (int16_t)std::min(32767, std::max(-32768, mixed[i] + (int)(s[ch == 2 ? i : i / 2] * g)));
					a += k;
					if (a >= total) c = nullptr;
				};
				add(cur, at);
				add(under, underAt);
				if (sounding && !cur && !under) { lastSound = now; if (closeAfter || closing) tail = TAIL; }
				else if (!sounding && tail > 0) tail--;
				p = mixed.data();
			}
			else if (cur && !under)
			{
				size_t total = cur->pcm.size() / openCh;
				frames = (snd_pcm_sframes_t)std::min<size_t>((size_t)frames, total - at);
				p = cur->pcm.data() + at * openCh;
				if (float g = gain; g < 0.999f)	// (Quiet: the block scaled, the clip itself as it was loaded)
				{
					mixed.resize((size_t)frames * openCh);
					for (size_t i = 0; i < mixed.size(); i++) mixed[i] = (int16_t)(p[i] * g);
					p = mixed.data();
				}
				at += (size_t)frames;
				if (at >= total) { playing = std::move(cur); lastSound = now; if (closeAfter || closing) tail = TAIL; }
			}
			else if (cur || under)
			{
				// both: summed (clipped) over the longer of what is left of them in this block
				std::vector<int32_t> acc(silence.size(), 0);
				size_t n = 0;
				auto add = [&](std::shared_ptr<const Clip>& c, size_t& a)
				{
					if (!c) return;
					size_t total = c->pcm.size() / openCh, k = std::min<size_t>((size_t)frames, total - a);
					for (size_t i = 0; i < k * openCh; i++) acc[i] += c->pcm[a * openCh + i];
					a += k; n = std::max(n, k);
					if (a >= total) c = nullptr;
				};
				add(cur, at);
				add(under, underAt);
				mixed.resize(n * openCh);
				const float g = gain;
				for (size_t i = 0; i < mixed.size(); i++) mixed[i] = (int16_t)std::min(32767, std::max(-32768, (int32_t)(acc[i] * g)));
				p = mixed.data();
				frames = (snd_pcm_sframes_t)n;
				if (!cur && !under) { lastSound = now; if (closeAfter || closing) tail = TAIL; }
			}
			else if (tail > 0) tail--;
			while (frames > 0)
			{
				snd_pcm_sframes_t w = snd_pcm_writei(pcm, p, (snd_pcm_uframes_t)frames);	// blocks while the buffer is full
				if (w < 0) { if (snd_pcm_recover(pcm, (int)w, 1) < 0) { closeDev(); cur = under = nullptr; tail = -1; retryAt = now + std::chrono::seconds(1); break; } continue; }
				frames -= w; p += w * openCh;
			}
		}
		closeDev();
#else
		std::unique_lock<std::mutex> l(m);
		for (;;)
		{
			cv.wait(l, [this] { return stop || closeNow || queued; });
			if (stop) break;
			closeNow = false;
			queued.reset();
		}
#endif
	}
}
