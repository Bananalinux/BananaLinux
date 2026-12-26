/* The RG DDS's headphone jack is an input device of the DSP's sound card, which registers after bananad starts. With
 * headphones in at boot, the device appears with its switch already set and no SW_HEADPHONE_INSERT follows: bananad
 * has to read the switch when /dev/input changes, or sound plays on the speakers. /dev/input is a folder of the
 * test's (DDS_AUDIO_TEST_TMP/input), and the jack's state comes from a stand-in EVIOCGSW. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <fcntl.h>
#include <dirent.h>
#include <sys/ioctl.h>
#include <linux/input.h>

static FILE *test_fopen(const char *path, const char *mode);
static int test_rename(const char *oldpath, const char *newpath);
static int test_open(const char *path, int flags, ...);
static DIR *test_opendir(const char *path);
static int test_ioctl(int fd, unsigned long req, ...);
#define fopen test_fopen
#define rename test_rename
#define open test_open
#define opendir test_opendir
#define ioctl test_ioctl
#define main bananad_main
#include "../bananad.c"
#undef main
#undef ioctl
#undef opendir
#undef open
#undef rename
#undef fopen

static int jack_in;

static const char *mapped(const char *path)
{
	static char out[1024];
	const char *tmp = getenv("DDS_AUDIO_TEST_TMP");
	if (!tmp) return path;
	if (!strcmp(path, "/run/banana/asound.conf.new") || !strcmp(path, "/run/banana/asound.conf")) {
		snprintf(out, sizeof out, "%s/asound.conf", tmp);
		return out;
	}
	if (!strcmp(path, "/run/banana/mixer.new") || !strcmp(path, "/run/banana/mixer")) {
		snprintf(out, sizeof out, "%s/mixer", tmp);
		return out;
	}
	if (!strncmp(path, "/dev/input", 10)) {
		snprintf(out, sizeof out, "%s/input%s", tmp, path + 10);
		return out;
	}
	return path;
}

static FILE *test_fopen(const char *path, const char *mode) { return fopen(mapped(path), mode); }
static int test_rename(const char *oldpath, const char *newpath) { return rename(mapped(oldpath), mapped(newpath)); }
static DIR *test_opendir(const char *path) { return opendir(mapped(path)); }
static int test_open(const char *path, int flags, ...)
{
	mode_t mode = 0;
	if (flags & O_CREAT) { va_list ap; va_start(ap, flags); mode = va_arg(ap, int); va_end(ap); }
	return open(mapped(path), flags, mode);
}
static int test_ioctl(int fd, unsigned long req, ...)
{
	(void)fd;
	va_list ap; va_start(ap, req); void *arg = va_arg(ap, void *); va_end(ap);
	if (_IOC_TYPE(req) == 'E' && _IOC_NR(req) == _IOC_NR(EVIOCGSW(0))) {
		size_t len = _IOC_SIZE(req);
		memset(arg, 0, len);
		if (jack_in) ((unsigned long *)arg)[SW_HEADPHONE_INSERT / (8 * sizeof(long))] |=
			1ul << (SW_HEADPHONE_INSERT % (8 * sizeof(long)));
		return 0;
	}
	if (_IOC_TYPE(req) == 'E' && _IOC_DIR(req) == _IOC_READ) { memset(arg, 0, _IOC_SIZE(req)); return 0; }
	return 0;
}

static int contains(const char *path, const char *needle)
{
	FILE *f = fopen(path, "r");
	if (!f) return 0;
	char buf[2048];
	size_t n = fread(buf, 1, sizeof buf - 1, f);
	fclose(f);
	buf[n] = 0;
	return strstr(buf, needle) != NULL;
}

int main(void)
{
	const char *tmp = getenv("DDS_AUDIO_TEST_TMP");
	if (!tmp) return 2;
	char conf[1024], dev[1024];
	snprintf(conf, sizeof conf, "%s/asound.conf", tmp);
	snprintf(dev, sizeof dev, "%s/input/event7", tmp);
	card_codec = card_speaker = 4;
	card_dds = 1;
	snprintf(cfg.mixer, sizeof cfg.mixer, "auto");
	/* bananad's start: the sound card's jack device isn't there yet */
	open_inputs();
	headphones = headphones_in();
	audio_route();
	if (headphones || !contains(conf, "pcm \"hw:4,0\"")) { fputs("start: not on the speakers\n", stderr); return 1; }
	/* the card registers, headphones already in: its jack device appears, and /dev/input's inotify says so */
	FILE *f = fopen(dev, "w");
	if (!f) return 2;
	fclose(f);
	jack_in = 1;
	inputs_changed();
	if (!headphones || !contains(conf, "pcm \"hw:4,1\"")) {
		fputs("headphones in when the jack's device appeared: sound stayed on the speakers\n", stderr);
		return 1;
	}
	/* the card goes away (unloaded, or the DSP restarting): the switch can't be read, so back to the speakers */
	unlink(dev);
	jack_in = 0;
	inputs_changed();
	if (headphones || !contains(conf, "pcm \"hw:4,0\"")) {
		fputs("the jack's device gone: sound stayed on the headphones\n", stderr);
		return 1;
	}
	puts("DDS headphones plugged in before the jack's device appeared: ok");
	return 0;
}
