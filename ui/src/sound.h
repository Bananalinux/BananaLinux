#pragma once
// banana-ui: the theme's menu sounds (rnds/sounds/*.wav) through ALSA. On the RG DS and RG DS Plus the device opens on
// the first sound, keeps playing silence between sounds and closes after 20 quiet seconds. On the DDS it starts with
// the menu, stays open while idle and resume() starts it during the return animation, before the first menu press.
// release() closes it when a game starts, so nothing holds the audio device while a game wants it. A launch's last cue
// (play(name, true)) closes it as soon as that sound has played out: on the RG DS Plus the close takes ~0.6 s (the
// aw88166 amplifiers' stop), which then runs during the launch animation's last frames instead of after them.
// A launch's cue plays over the sound before it (the "ready" chime A starts the launch with) instead of cutting it off;
// any other new sound cuts the one playing.
// The theme's sounds are loaded again when the theme changes (reload); the intro and the outro always play the menu's
// own sounds (playBase), whichever theme is chosen.
// The home menu's music (music()) is one more voice on the same stream: with it wanted the device opens at 48 kHz
// stereo and everything is mixed, so a cue never cuts it. It fades in and out, keeps its place while a game runs, and
// doesn't follow `enabled` (the menu sounds' switch).
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace banana
{
	class Sound
	{
	public:
		explicit Sound(const std::string& dir, const std::string& own = "");
		~Sound();
		void play(const std::string& name, bool closeAfter = false);	// closeAfter: the device closed once it has played
		void playBase(const std::string& name) { play("base:" + name); }	// the menu's own sound, not the theme's
		// the theme's sounds again (rnds::themeFiles: the theme changed); own: a folder with a built-in theme's own
		void reload(const std::string& dir, const std::string& own = "");
		// the music: its .ogg ("": none), its level, and whether it should be heard now. Called at every turn of the
		// menu's loop; a launch's last cue and release() end it until the next call
		void music(const std::string& path, float level, bool wanted);
		// close the device now (a game is starting); wait: until it is closed, else the close goes on in the sound thread
		// (a game opening the device meanwhile waits in the kernel for it, while everything before its open goes on)
		void release(bool wait = true);
		void resume();	// the menu is back: start the DDS's silent stream before navigation resumes
		bool enabled = true;
		std::atomic<float> gain{ 1.0f };	// Settings > Look & sound > Sound > Menu sounds: 1 Normal, less Quiet

	private:
		struct Clip { std::vector<int16_t> pcm; int rate = 44100, channels = 2; };
		std::map<std::string, std::shared_ptr<const Clip>> clips;	// (under m: reload swaps them while one may play)
		std::thread th;
		std::mutex m;
		std::condition_variable cv;
		std::shared_ptr<const Clip> queued;
		bool stop = false, closeNow = false, closeAfterQueued = false;
		bool menuActive = true;
		std::string musicPath;
		float musicLevel = 0;
		bool musicWanted = false;
		void run();
	};
}
