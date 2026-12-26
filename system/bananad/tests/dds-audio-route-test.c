#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *test_fopen(const char *path, const char *mode);
static int test_rename(const char *oldpath, const char *newpath);
#define fopen test_fopen
#define rename test_rename
#define main bananad_main
#include "../bananad.c"
#undef main
#undef rename
#undef fopen

static const char *mapped(const char *path)
{
	static char out[1024];
	const char *tmp = getenv("DDS_AUDIO_TEST_TMP");
	if (!tmp) return path;
	if (strcmp(path, "/run/banana/asound.conf.new") == 0 || strcmp(path, "/run/banana/asound.conf") == 0) {
		snprintf(out, sizeof out, "%s/asound.conf", tmp);
		return out;
	}
	if (strcmp(path, "/run/banana/mixer.new") == 0 || strcmp(path, "/run/banana/mixer") == 0) {
		snprintf(out, sizeof out, "%s/mixer", tmp);
		return out;
	}
	return path;
}

static FILE *test_fopen(const char *path, const char *mode) { return fopen(mapped(path), mode); }
static int test_rename(const char *oldpath, const char *newpath) { return rename(mapped(oldpath), mapped(newpath)); }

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
	card_codec = card_speaker = 4;
	card_dds = 1;
	headphones = 0;
	snprintf(cfg.mixer, sizeof cfg.mixer, "auto");
	audio_route();
	char path[1024];
	snprintf(path, sizeof path, "%s/asound.conf", tmp);
	if (!contains(path, "pcm \"hw:4,0\" format S16_LE channels 2 rate 48000") ||
	    !contains(path, "pcm \"hw:4,2\" format S16_LE channels 2 rate 48000") ||
	    !contains(path, "ctl.!default { type hw card 4 }")) {
		fputs("DDS speaker route did not select the default ALSA playback/capture PCMs\n", stderr);
		return 1;
	}
	headphones = 1;
	audio_route();
	if (!contains(path, "pcm \"hw:4,1\" format S16_LE channels 2 rate 48000") ||
	    !contains(path, "pcm \"hw:4,2\" format S16_LE channels 2 rate 48000")) {
		fputs("DDS headphone route did not switch the default ALSA playback PCM\n", stderr);
		return 1;
	}
	if (!contains(path, "# bananad: where sound plays now (headphones)")) {
		fputs("DDS headphone route is logged as another place\n", stderr);
		return 1;
	}
	char mixer[1024];
	snprintf(mixer, sizeof mixer, "%s/mixer", tmp);
	if (!contains(mixer, "4 HPHL|HPHR")) {
		fputs("DDS headphone route did not select the paired headphone volume controls\n", stderr);
		return 1;
	}
	char ucm[1024];
	snprintf(ucm, sizeof ucm, "%s/ucm.log", tmp);
	if (!contains(ucm, "set _verb HiFi set _enadev Mic set _enadev Speaker") ||
	    !contains(ucm, "set _verb HiFi set _enadev Mic set _enadev Headphones")) {
		fputs("DDS route switch did not activate the matching UCM devices\n", stderr);
		return 1;
	}
	headphones = 0;
	audio_route();
	if (!contains(path, "pcm \"hw:4,0\" format S16_LE channels 2 rate 48000") ||
	    !contains(ucm, "set _verb HiFi set _enadev Mic set _enadev Speaker")) {
		fputs("DDS return to speakers did not restore default ALSA playback PCM\n", stderr);
		return 1;
	}
	puts("DDS default ALSA PCM route switching: ok");
	return 0;
}
