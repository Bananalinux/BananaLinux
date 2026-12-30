// banana-ui: the companion export's file and its RetroAchievements block (complink.h)
#include "complink.h"
#include <unistd.h>

namespace banana
{
	bool CompLink::create(const std::string& p)
	{
		close();
		shm = bcomp_create(p.c_str());
		if (shm) path = p;
		return shm != nullptr;
	}

	void CompLink::close()
	{
		if (!shm) return;
		bcomp_unmap(shm);
		shm = nullptr;
		unlink(path.c_str());
	}

	bool CompLink::ra(bcomp_ra& out) const
	{
		if (!shm) return false;
		return bcomp_ra_read(shm, &out) == 0 && out.state != BCOMP_RA_NONE;
	}
}
