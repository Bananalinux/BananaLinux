#include "dds_osd.h"
#include <cassert>
#include <fcntl.h>
#include <string>
#include <unistd.h>

static constexpr time_t WALL = 1000;

int main(int argc, char** argv)
{
	assert(argc == 2);
	const std::string path = std::string(argv[1]) + "/osd";
	const std::string next = path + ".new";
	const auto write = [&](const char* text, time_t seconds = WALL, long nanos = 0) {
		FILE* file = std::fopen(next.c_str(), "w");
		assert(file);
		assert(std::fputs(text, file) >= 0);
		assert(std::fclose(file) == 0);
		const timespec stamp[2] = {{seconds, nanos}, {seconds, nanos}};
		assert(utimensat(AT_FDCWD, next.c_str(), stamp, 0) == 0);
		assert(std::rename(next.c_str(), path.c_str()) == 0);
	};
	using Result = DdsOsd::Result;
	DdsOsd osd;
	assert(osd.Poll(path.c_str(), 0, WALL) == Result::Unchanged);
	assert(!osd.Active(0));

	write("volume 45\n");
	assert(osd.Poll(path.c_str(), 100, WALL) == Result::Updated);
	assert(osd.Percent() == 45 && !osd.Brightness());
	assert(osd.Since() == 100 && osd.Until() == 1600);
	assert(osd.Active(1599) && !osd.Active(1600));
	assert(osd.Poll(path.c_str(), 200, WALL) == Result::Unchanged);
	assert(!osd.Active(1600)); // Polling the same file never extends the card.

	write("volume 45\n"); // An atomic replacement at the same level is still another key.
	assert(osd.Poll(path.c_str(), 300, WALL) == Result::Updated);
	assert(osd.Since() == 100 && osd.Until() == 1800);
	assert(osd.Active(1799) && !osd.Active(1800));

	// A writer that keeps the inode can publish two updates within the same second.
	FILE* file = std::fopen(path.c_str(), "w");
	assert(file);
	assert(std::fputs("brightness 100\n", file) >= 0);
	assert(std::fclose(file) == 0);
	const timespec stamp[2] = {{WALL, 1}, {WALL, 1}};
	assert(utimensat(AT_FDCWD, path.c_str(), stamp, 0) == 0);
	assert(osd.Poll(path.c_str(), 500, WALL) == Result::Updated);
	assert(osd.Percent() == 100 && osd.Brightness());

	write("volume 0\n");
	assert(osd.Poll(path.c_str(), 600, WALL) == Result::Updated);
	assert(osd.Percent() == 0 && !osd.Brightness());
	for (const char* invalid : {"volume -1\n", "volume 101\n", "unknown 25\n", "volume\n", ""}) {
		write(invalid);
		assert(osd.Poll(path.c_str(), 700, WALL) == Result::Invalid);
		assert(osd.Poll(path.c_str(), 800, WALL) == Result::Unchanged);
		assert(osd.Percent() == 0);
	}

	write("volume 80\n", WALL - 3);
	DdsOsd startup;
	assert(startup.Poll(path.c_str(), 0, WALL) == Result::Unchanged);
	assert(!startup.Active(0));
	write("volume 80\n", WALL + 1);
	assert(startup.Poll(path.c_str(), 0, WALL) == Result::Unchanged);
	write("volume 80\n", WALL - 2);
	assert(startup.Poll(path.c_str(), 0, WALL) == Result::Updated);
	assert(startup.Active(1499) && !startup.Active(1500));
	write("brightness 20\n");
	assert(startup.Poll(path.c_str(), 1600, WALL) == Result::Updated);
	assert(startup.Since() == 1600 && startup.Until() == 3100);

	assert(unlink(path.c_str()) == 0);
	assert(startup.Poll(path.c_str(), 3100, WALL) == Result::Unchanged);
	assert(!startup.Active(3100));
	assert(startup.Poll("/dev/null/osd", 3100, WALL) == Result::Error);

	std::puts("azahar-osd-test: passed");
}
