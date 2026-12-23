#include "buzz.h"
#include <cstdio>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace banana
{
	// how hard (of 65535) and how long (ms): a tile picked up is felt a little more than one put down
	static const struct { unsigned short strength, ms; } TAP[Buzz::TAPS] = { { 0x7000, 30 }, { 0x5000, 20 } };

	bool Buzz::open()
	{
		for (int i = 0; i < 32; i++)
		{
			char path[32];
			snprintf(path, sizeof path, "/dev/input/event%d", i);
			fd = ::open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
			if (fd < 0) continue;
			// the handheld's own motor has no buttons; a controller that rumbles does
			unsigned long types = 0, ff[FF_CNT / (8 * sizeof(long)) + 1] = {};
			const int bits = 8 * sizeof(long);
			if (ioctl(fd, EVIOCGBIT(0, sizeof types), &types) >= 0 && (types >> EV_FF & 1) && !(types >> EV_KEY & 1)
				&& ioctl(fd, EVIOCGBIT(EV_FF, sizeof ff), ff) >= 0 && (ff[FF_RUMBLE / bits] >> (FF_RUMBLE % bits) & 1))
			{
				bool all = true;
				for (int t = 0; t < TAPS && all; t++)
				{
					ff_effect e = {};
					e.type = FF_RUMBLE;
					e.id = -1;
					e.replay.length = TAP[t].ms;
					e.u.rumble.strong_magnitude = TAP[t].strength;
					all = ioctl(fd, EVIOCSFF, &e) >= 0;
					ids[t] = e.id;
				}
				if (all) return true;
			}
			close();
		}
		return false;
	}

	void Buzz::close()
	{
		if (fd >= 0) ::close(fd);	// (the kernel drops its pulses)
		fd = -1;
	}

	void Buzz::play(Tap t)
	{
		if (fd < 0 && !open()) return;
		input_event e = {};
		e.type = EV_FF;
		e.code = (unsigned short)ids[t];
		e.value = 1;
		if (write(fd, &e, sizeof e) != (ssize_t)sizeof e) close();	// (looked for again at the next)
	}
}
