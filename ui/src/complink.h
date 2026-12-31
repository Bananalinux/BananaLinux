#pragma once
// banana-ui: the universal companion export (bcomp.h; the spec: ~/banana-emu/common/COMPANION-SPEC.md). banana-ui creates
// /run/banana/companion.shm before the game starts and names it in BANANA_COMPANION; a producer (BananaFront, BananaDS)
// attaches to it. A companion app (compapp.h) asks it for the game's memory; the game panel reads the emulator's
// RetroAchievements block. RetroArch never attaches: compapp::Relay answers an app in its place.
#include "bcomp.h"
#include <string>

namespace banana
{
	class CompLink
	{
	public:
		~CompLink() { close(); }
		bool create(const std::string& path = BCOMP_DEFAULT_PATH);
		void close();
		bool open() const { return shm != nullptr; }
		bool attached() const { return shm && bcomp_attached(shm); }
		// a consistent copy of the RetroAchievements block (false: none, or the producer was writing)
		bool ra(bcomp_ra& out) const;
		const bcomp_shm* raw() const { return shm; }
	private:
		bcomp_shm* shm = nullptr;
		std::string path;
	};
}
