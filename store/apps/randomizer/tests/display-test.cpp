#include <sys/ioctl.h>
#include <sys/mman.h>
#include <cstdarg>
#include <cstdlib>
#include <map>
#include <vector>

static int fake_ioctl(int fd, unsigned long request, ...);
static void *fake_mmap(void *, size_t, int, int, int, off_t);
static int fake_munmap(void *, size_t);
#define ioctl fake_ioctl
#define mmap fake_mmap
#define munmap fake_munmap
#define main randomizer_main
#include "../banana-randomizer.cpp"
#undef main
#undef ioctl
#undef mmap
#undef munmap

struct FakeBuffer {
	uint32_t width, height, pitch;
	uint8_t *map = nullptr;
};
static std::map<uint32_t, FakeBuffer> buffers;
static std::map<uint32_t, uint32_t> framebuffers;
static std::map<uint32_t, uint32_t> shown;
static uint32_t next_handle = 1;
static int card1_opens;
static bool legacy;

static int fake_ioctl(int fd, unsigned long request, ...)
{
	va_list ap;
	va_start(ap, request);
	void *arg = va_arg(ap, void *);
	va_end(ap);
	char link[64], path[512];
	snprintf(link, sizeof link, "/proc/self/fd/%d", fd);
	ssize_t n = readlink(link, path, sizeof path - 1);
	if (n < 0) return -1;
	path[n] = 0;
	if (strstr(path, "/event")) {
		if (request == EVIOCGBIT(EV_KEY, sizeof(unsigned long) * (KEY_MAX / (8 * sizeof(long)) + 1))) {
			auto *bits = (unsigned long *)arg;
			bits[BTN_TOUCH / (8 * sizeof(long))] |= 1ul << (BTN_TOUCH % (8 * sizeof(long)));
			return 0;
		}
		if (request == EVIOCGBIT(EV_ABS, sizeof(unsigned long) * (ABS_MAX / (8 * sizeof(long)) + 1))) {
			auto *bits = (unsigned long *)arg;
			for (int axis : { ABS_MT_POSITION_X, ABS_MT_POSITION_Y })
				bits[axis / (8 * sizeof(long))] |= 1ul << (axis % (8 * sizeof(long)));
			return 0;
		}
		if (request == EVIOCGABS(ABS_MT_POSITION_X) || request == EVIOCGABS(ABS_MT_POSITION_Y)) {
			auto *axis = (input_absinfo *)arg;
			axis->minimum = 0;
			axis->maximum = request == EVIOCGABS(ABS_MT_POSITION_X) ? 719 : 959;
			return 0;
		}
		errno = EINVAL;
		return -1;
	}
	const bool card1 = strstr(path, "/card1") != nullptr;
	if (request == DRM_IOCTL_MODE_GETRESOURCES) {
		auto *r = (drm_mode_card_res *)arg;
		if (r->connector_id_ptr) {
			auto *conns = (uint32_t *)(uintptr_t)r->connector_id_ptr;
			auto *crtcs = (uint32_t *)(uintptr_t)r->crtc_id_ptr;
			conns[0] = 101;
			crtcs[0] = 301;
			if (card1) { conns[1] = 102; crtcs[1] = 302; }
		} else if (card1) ++card1_opens;
		r->count_connectors = r->count_crtcs = card1 ? 2 : 1;
		return 0;
	}
	if (request == DRM_IOCTL_MODE_GETCONNECTOR) {
		auto *c = (drm_mode_get_connector *)arg;
		bool top = c->connector_id == 101;
		c->connector_type = DRM_MODE_CONNECTOR_DSI;
		c->connector_type_id = legacy ? (top ? 2 : 1) : (top ? 1 : 2);
		c->connection = DRM_MODE_CONNECTED;
		c->encoder_id = top ? 201 : 202;
		if (c->modes_ptr) {
			auto *mode = (drm_mode_modeinfo *)(uintptr_t)c->modes_ptr;
			mode[0].hdisplay = legacy ? 640 : 720;
			mode[0].vdisplay = legacy ? 480 : top ? 1200 : 960;
			((uint32_t *)(uintptr_t)c->encoders_ptr)[0] = c->encoder_id;
			((uint32_t *)(uintptr_t)c->props_ptr)[0] = 401;
			((uint64_t *)(uintptr_t)c->prop_values_ptr)[0] = legacy ? 0 : 2;
		}
		c->count_modes = c->count_encoders = c->count_props = 1;
		return 0;
	}
	if (request == DRM_IOCTL_MODE_GETPROPERTY) {
		strcpy(((drm_mode_get_property *)arg)->name, "panel orientation");
		return 0;
	}
	if (request == DRM_IOCTL_MODE_GETENCODER) {
		auto *e = (drm_mode_get_encoder *)arg;
		e->crtc_id = e->encoder_id == 201 ? 301 : 302;
		e->possible_crtcs = e->encoder_id == 201 ? 1 : 2;
		return 0;
	}
	if (request == DRM_IOCTL_MODE_GETCRTC) { errno = EINVAL; return -1; }
	if (request == DRM_IOCTL_MODE_CREATE_DUMB) {
		auto *d = (drm_mode_create_dumb *)arg;
		d->handle = next_handle++;
		d->pitch = d->width * 4 + 64;
		d->size = (uint64_t)d->pitch * d->height;
		buffers[d->handle] = { d->width, d->height, d->pitch, nullptr };
		return 0;
	}
	if (request == DRM_IOCTL_MODE_ADDFB) {
		auto *f = (drm_mode_fb_cmd *)arg;
		f->fb_id = f->handle + 500;
		framebuffers[f->fb_id] = f->handle;
		return 0;
	}
	if (request == DRM_IOCTL_MODE_MAP_DUMB) {
		auto *m = (drm_mode_map_dumb *)arg;
		m->offset = m->handle;
		return 0;
	}
	if (request == DRM_IOCTL_MODE_SETCRTC) {
		auto *c = (drm_mode_crtc *)arg;
		shown[*(uint32_t *)(uintptr_t)c->set_connectors_ptr] = c->fb_id;
		return 0;
	}
	if (request == DRM_IOCTL_SET_MASTER || request == DRM_IOCTL_DROP_MASTER ||
	    request == DRM_IOCTL_MODE_RMFB || request == DRM_IOCTL_MODE_DESTROY_DUMB) return 0;
	errno = EINVAL;
	return -1;
}

static void *fake_mmap(void *, size_t size, int, int, int, off_t offset)
{
	uint8_t *p = (uint8_t *)calloc(1, size);
	buffers[(uint32_t)offset].map = p;
	return p;
}

static int fake_munmap(void *p, size_t)
{
	free(p);
	return 0;
}

static void check(bool ok, const char *what)
{
	if (!ok) { fprintf(stderr, "FAIL randomizer display: %s\n", what); exit(1); }
}

int main()
{
	char dir[] = "/tmp/randomizer-display-XXXXXX";
	check(mkdtemp(dir) != nullptr, "create device directory");
	for (const char *name : { "card0", "card1", "card1-DSI-1" }) {
		std::string path = std::string(dir) + "/" + name;
		int fd = ::open(path.c_str(), O_CREAT | O_RDWR, 0600);
		check(fd >= 0, "create fake card");
		close(fd);
	}
	{
		banana::Display display;
		std::string error;
		check(display.open("DSI-1", error, dir), error.c_str());
		check(card1_opens == 1, "prefer the card with both panels");
		check(display.width() == 960 && display.height() == 720, "DDS common upright frame");
		const auto top = display.touchTransform(0), bottom = display.touchTransform(1);
		check(top.nativeWidth == 720 && top.nativeHeight == 1200 && top.rotation == 270 && top.offsetY == 120,
			"top connector, rotation and centered frame");
		check(bottom.nativeWidth == 720 && bottom.nativeHeight == 960 && bottom.rotation == 270 &&
			bottom.offsetX == 0 && bottom.offsetY == 0, "bottom connector and rotation");
		float x, y;
		banana::mapTouch(719, 959, 0, 719, 0, 959, bottom, true, x, y);
		check(x == 959 && y == 0, "DDS bottom touch follows the menu's inverted axes and rotation");

		std::vector<uint32_t> a(960 * 720, 0x112233), b(960 * 720, 0x445566);
		a[0] = 0xabcdef;
		b[0] = 0x123456;
		const uint32_t *screens[] = { a.data(), b.data() };
		check(display.present(screens), "modeset both panels");
		check(shown.size() == 2, "both connectors shown");
		const FakeBuffer &tb = buffers.at(framebuffers.at(shown.at(101)));
		const FakeBuffer &bb = buffers.at(framebuffers.at(shown.at(102)));
		check(tb.width == 720 && tb.height == 1200 && bb.width == 720 && bb.height == 960,
			"each scanout has its own native size");
		check(*(uint32_t *)(tb.map + (size_t)1079 * tb.pitch) == a[0], "top pixels turned and centered");
		check(*(uint32_t *)(bb.map + (size_t)959 * bb.pitch) == b[0], "bottom pixels turned with padded pitch");
		check(*(uint32_t *)tb.map == 0, "top panel margin remains black");

		std::string input_dir = std::string(dir) + "/input", sys_dir = std::string(dir) + "/sys";
		std::string touch_dir = std::string(dir) + "/a8c000.i2c", top_dir = std::string(dir) + "/a90000.i2c";
		check(!mkdir(input_dir.c_str(), 0700) && !mkdir(sys_dir.c_str(), 0700) &&
			!mkdir(touch_dir.c_str(), 0700) && !mkdir(top_dir.c_str(), 0700), "create input fixtures");
		for (const char *name : { "event6", "event7" }) {
			std::string device = input_dir + "/" + name, sys = sys_dir + "/" + name;
			check(!mkfifo(device.c_str(), 0600) && !mkdir(sys.c_str(), 0700) &&
				!symlink(name[5] == '7' ? touch_dir.c_str() : top_dir.c_str(), (sys + "/device").c_str()),
				"create touchscreen fixture");
		}
		{
			banana::Input input;
			input.open(bottom, true, "a8c000.i2c", input_dir, sys_dir);
			std::vector<int> fds = input.fds();
			check(fds.size() == 1, "only the bottom touchscreen is opened");
			int writer = ::open((input_dir + "/event7").c_str(), O_WRONLY | O_NONBLOCK);
			check(writer >= 0, "open bottom touchscreen writer");
			auto event = [&](unsigned short type, unsigned short code, int value) {
				input_event e = {};
				e.type = type; e.code = code; e.value = value;
				check(write(writer, &e, sizeof e) == sizeof e, "write touchscreen event");
			};
			int taps = 0, tx = -1, ty = -1;
			auto read = [&] {
				input.read(fds[0], [&](const banana::InputEvent &e) { ++taps; tx = e.x; ty = e.y; });
			};
			for (int i = 0; i < 2; ++i) {
				event(EV_ABS, ABS_MT_TRACKING_ID, i + 1);
				if (!i) {
					event(EV_ABS, ABS_MT_POSITION_X, 719);
					event(EV_ABS, ABS_MT_POSITION_Y, 959);
				}
				event(EV_KEY, BTN_TOUCH, 1);
				event(EV_SYN, SYN_REPORT, 0);
				event(EV_ABS, ABS_MT_TRACKING_ID, -1);
				event(EV_KEY, BTN_TOUCH, 0);
				event(EV_SYN, SYN_REPORT, 0);
				read();
			}
			check(taps == 2 && tx == 959 && ty == 0, "one mapped bottom tap per gesture, including repeated positions");
			close(writer);
		}
		for (const char *name : { "event6", "event7" }) {
			unlink((input_dir + "/" + name).c_str());
			unlink((sys_dir + "/" + name + "/device").c_str());
			rmdir((sys_dir + "/" + name).c_str());
		}
		rmdir(input_dir.c_str()); rmdir(sys_dir.c_str());
		rmdir(touch_dir.c_str()); rmdir(top_dir.c_str());
	}
	legacy = true;
	{
		banana::Display display;
		std::string error;
		check(display.open("DSI-2", error, dir), error.c_str());
		check(display.width() == 640 && display.height() == 480, "unrotated panels still work");
		const auto t = display.touchTransform(0);
		check(t.rotation == 0 && t.offsetX == 0 && t.offsetY == 0, "legacy top panel stays unrotated");
		std::vector<uint32_t> frame(640 * 480, 0x123456);
		const uint32_t *screens[] = { frame.data(), frame.data() };
		check(display.present(screens), "legacy modeset");
		const FakeBuffer &fb = buffers.at(framebuffers.at(shown.at(101)));
		check(*(uint32_t *)(fb.map + fb.pitch) == 0x123456, "legacy scanout respects padded pitch");
	}
	check(!unlink((std::string(dir) + "/card1").c_str()), "remove second card");
	{
		banana::Display display;
		std::string error;
		check(display.open("DSI-2", error, dir), error.c_str());
		check(display.width() == 640 && display.height() == 480, "single panel still works");
	}
	for (const char *name : { "card0", "card1", "card1-DSI-1" })
		unlink((std::string(dir) + "/" + name).c_str());
	rmdir(dir);
	puts("randomizer display-test: ok");
	return 0;
}
