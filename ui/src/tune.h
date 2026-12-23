#pragma once
// The home menu's music: one Ogg Vorbis file (48 kHz stereo) read over and over with no gap. The packed file stays in
// memory (~1 MB), so no block waits for the SD card; only what is about to play is decoded.
#include <cstdint>
#include <string>
#include <vector>

struct stb_vorbis;

namespace banana
{
	class Tune
	{
	public:
		Tune() = default;
		Tune(const Tune&) = delete;
		Tune& operator=(const Tune&) = delete;
		~Tune() { close(); }
		bool open(const std::string& path);	// false: no such file, or not 48 kHz stereo Vorbis
		void close();
		bool isOpen() const { return v != nullptr; }
		void read(int16_t* out, int frames);	// the next frames, left and right; from the start again after the last

	private:
		std::vector<uint8_t> file;
		stb_vorbis* v = nullptr;
	};
}
