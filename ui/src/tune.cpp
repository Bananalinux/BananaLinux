#include "tune.h"
#include <cstdio>
#include <cstring>

#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_STDIO
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#include "../third_party/stb_vorbis.c"
#pragma GCC diagnostic pop

namespace banana
{
	bool Tune::open(const std::string& path)
	{
		close();
		FILE* f = fopen(path.c_str(), "rb");
		if (!f) return false;
		fseek(f, 0, SEEK_END);
		const long n = ftell(f);
		rewind(f);
		if (n > 0 && n < 16 << 20) file.resize((size_t)n);
		const bool all = !file.empty() && fread(file.data(), 1, file.size(), f) == file.size();
		fclose(f);
		if (all) v = stb_vorbis_open_memory(file.data(), (int)file.size(), nullptr, nullptr);
		if (v)
		{
			const stb_vorbis_info i = stb_vorbis_get_info(v);
			if (i.sample_rate == 48000 && i.channels == 2) return true;
		}
		close();
		return false;
	}

	void Tune::close()
	{
		if (v) stb_vorbis_close(v);
		v = nullptr;
		std::vector<uint8_t>().swap(file);
	}

	void Tune::read(int16_t* out, int frames)
	{
		bool again = false;
		while (v && frames > 0)
		{
			const int n = stb_vorbis_get_samples_short_interleaved(v, 2, out, frames * 2);
			if (n > 0) { out += n * 2; frames -= n; again = false; continue; }
			if (again) break;	// (nothing after a rewind: a broken file)
			stb_vorbis_seek_start(v);
			again = true;
		}
		if (frames > 0) memset(out, 0, (size_t)frames * 2 * sizeof *out);
	}
}
