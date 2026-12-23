/* The home menu's tunes and sounds: original, every sound computed here (no samples). make.sh writes the shipped
 * files. synth <a|b|c|cues> <out.wav>: slow-peel, under-the-leaves, pocket-sunshine, or the sounds in a row.
 * The loop has no seam: notes ring round the end into the start, and the room is run through twice. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 48000
#define MAXN (SR * 120)
static double dryL[MAXN], dryR[MAXN], wetL[MAXN], wetR[MAXN];
static int N;		/* the loop's length in samples */
static double beat;	/* a quarter note's seconds */
static double swing;	/* how late every second eighth is, in eighths */

static uint32_t seed = 12345;
static double rnd(void) { seed = seed * 1664525u + 1013904223u; return seed / 2147483648.0 - 1; }

static double hz(int m) { return 440 * pow(2, (m - 69) / 12.0); }

static void put(int at, double v, double pan, double send)
{
	int i = ((at % N) + N) % N;
	double l = v * sqrt(0.5 * (1 - pan)), r = v * sqrt(0.5 * (1 + pan));
	dryL[i] += l; dryR[i] += r;
	wetL[i] += l * send; wetR[i] += r * send;
}

/* a struck or plucked bar: partials that die at their own speed */
static void bar_(double t, int m, double vel, double pan, double send, const double *part, int np, double tick)
{
	double f = hz(m), ph[4] = { 0 }, low = 0;
	int n = (int)(SR * 3.0), at = (int)(t * SR);
	for (int i = 0; i < n; i++)
	{
		double s = (double)i / SR, v = 0, rel = i > n - 2400 ? (n - i) / 2400.0 : 1;
		for (int k = 0; k < np; k++)
		{
			if (f * part[k * 3] > 16000) continue;
			v += part[k * 3 + 1] * exp(-s / (part[k * 3 + 2] * pow(440 / f, 0.45))) * sin(ph[k]);
			ph[k] += 2 * M_PI * f * part[k * 3] / SR;
		}
		low += 0.35 * (rnd() - low);
		v += tick * low * exp(-s / 0.004);
		put(at + i, v * vel * (i < 48 ? i / 48.0 : 1) * rel, pan, send);
	}
}
/* ratio, level, decay in seconds at A4 */
static const double KALIMBA[] = { 1, 1, 0.62, 2.0, 0.10, 0.30, 5.42, 0.13, 0.09, 8.9, 0.04, 0.05 };
static const double MARIMBA[] = { 1, 1, 0.34, 3.93, 0.20, 0.09, 9.6, 0.05, 0.03 };
static const double BELL[] = { 1, 1, 1.15, 2.0, 0.22, 0.75, 3.01, 0.10, 0.40, 5.98, 0.03, 0.18 };

/* an electric piano: one sine bent by another, softer as it dies */
static void epiano(double t, int m, double len, double vel, double pan, double send)
{
	double f = hz(m), a = 0, b = 0, c = 0;
	int n = (int)((len + 0.5) * SR), at = (int)(t * SR);
	for (int i = 0; i < n; i++)
	{
		double s = (double)i / SR, e = exp(-s / 1.5) * (1 - exp(-s / 0.004)), r = s > len ? exp(-(s - len) / 0.09) : 1;
		if (i > n - 960) r *= (n - i) / 960.0;
		double mod = 0.9 * vel * exp(-s / 0.45) * sin(b), tine = 0.05 * exp(-s / 0.10) * sin(c);
		put(at + i, vel * r * e * (sin(a + mod) + tine), pan + 0.18 * sin(2 * M_PI * 1.1 * (t + s)), send);
		a += 2 * M_PI * f / SR; b += 2 * M_PI * f / SR; c += 2 * M_PI * f * 7 / SR;
	}
}

/* a small nylon string (Karplus-Strong) */
static void pluck(double t, int m, double len, double vel, double pan, double send)
{
	static double d[4096];
	double f = hz(m), per = SR / f - 0.5, lp = 0, last = 0, dc = 0;
	int p = (int)per, n = (int)((len + 0.15) * SR), at = (int)(t * SR);
	double fr = per - p, fb = pow(0.001, 1 / (f * 1.7));
	for (int i = 0; i <= p; i++) { lp += 0.28 * (rnd() - lp); d[i] = lp; }
	for (int i = 0; i <= p; i++) dc += d[i] / (p + 1);
	for (int i = 0; i <= p; i++) d[i] -= dc;
	for (int i = 0, k = 0; i < n; i++, k = (k + 1) % (p + 1))
	{
		int k1 = (k + 1) % (p + 1);
		double x = d[k1] * fr + d[k] * (1 - fr), y = fb * (0.5 * x + 0.5 * last);
		last = x;
		d[k] = y;
		double s = (double)i / SR, r = s > len ? exp(-(s - len) / 0.03) : 1;
		put(at + i, vel * 2.6 * x * r * (i < 72 ? i / 72.0 : 1) * (i > n - 480 ? (n - i) / 480.0 : 1), pan, send);
	}
}

/* a warm held chord note: three soft voices a little apart */
static void pad(double t, int m, double len, double vel, double pan, double send)
{
	double f = hz(m), ph[3] = { 0.1, 2.2, 4.1 }, lo = 0, lo2 = 0;
	static const double det[3] = { 0.9973, 1, 1.0029 };
	int n = (int)((len + 1.4) * SR), at = (int)(t * SR);
	for (int i = 0; i < n; i++)
	{
		double s = (double)i / SR, e = 1 - exp(-s / 0.55), v = 0;
		if (s > len) e *= exp(-(s - len) / 0.45);
		if (i > n - 2400) e *= (n - i) / 2400.0;
		for (int k = 0; k < 3; k++)
		{
			v += sin(ph[k]) + 0.30 * sin(2 * ph[k]) + 0.16 * sin(3 * ph[k]) + 0.07 * sin(4 * ph[k]);
			ph[k] += 2 * M_PI * f * det[k] / SR;
		}
		double c = 0.07 + 0.03 * sin(2 * M_PI * 0.13 * (t + s));
		lo += c * (v - lo); lo2 += c * (lo - lo2);
		put(at + i, vel * e * lo2 * 0.4, pan + 0.35 * sin(2 * M_PI * 0.21 * (t + s) + m), send);
	}
}

/* somebody whistling, or nearly */
static void whistle(double t, int m, int from, double len, double vel, double pan, double send)
{
	double ph = 0, br = 0, br2 = 0;
	int n = (int)((len + 0.12) * SR), at = (int)(t * SR);
	for (int i = 0; i < n; i++)
	{
		double s = (double)i / SR, g = exp(-s / 0.028), vib = 0.10 * (1 - exp(-s / 0.35)) * sin(2 * M_PI * 5.1 * s);
		double f = hz(m) * pow(2, ((from ? (from - m) * g : -0.6 * g) + vib) / 12);
		double e = (1 - exp(-s / 0.03)) * (s > len ? exp(-(s - len) / 0.035) : 1) * (0.86 + 0.14 * exp(-s / 0.3));
		if (i > n - 480) e *= (n - i) / 480.0;
		double w = rnd();
		br += 0.25 * (w - br); br2 += 0.06 * (br - br2);
		ph += 2 * M_PI * f / SR;
		put(at + i, vel * e * (sin(ph) + 0.10 * sin(2 * ph) + 0.03 * sin(3 * ph) + 0.10 * (br - br2)), pan, send);
	}
}

static void bass(double t, int m, double len, double vel)
{
	double f = hz(m), ph = 0;
	int n = (int)((len + 0.2) * SR), at = (int)(t * SR);
	for (int i = 0; i < n; i++)
	{
		double s = (double)i / SR, e = (1 - exp(-s / 0.006)) * exp(-s / 0.9) * (s > len ? exp(-(s - len) / 0.045) : 1);
		if (i > n - 480) e *= (n - i) / 480.0;
		/* (the overtones are what a handheld's speaker can play of it) */
		put(at + i, vel * e * (sin(ph) + 0.38 * exp(-s / 0.35) * sin(2 * ph) + 0.16 * exp(-s / 0.2) * sin(3 * ph)), 0, 0.03);
		ph += 2 * M_PI * f / SR;
	}
}

static void shaker(double t, double vel, double len, double pan)
{
	double lo = 0, lo2 = 0;
	int n = (int)(0.16 * SR), at = (int)(t * SR);
	for (int i = 0; i < n; i++)
	{
		double s = (double)i / SR, w = rnd();
		lo += 0.55 * (w - lo); lo2 += 0.40 * (lo - lo2);
		put(at + i, vel * (lo - lo2) * (1 - exp(-s / 0.008)) * exp(-s / len), pan, 0.12);
	}
}

static void thump(double t, double vel)
{
	double ph = 0;
	int n = (int)(0.3 * SR), at = (int)(t * SR);
	for (int i = 0; i < n; i++)
	{
		double s = (double)i / SR;
		ph += 2 * M_PI * (52 + 75 * exp(-s / 0.02)) / SR;
		put(at + i, vel * sin(ph) * exp(-s / 0.075) * (1 - exp(-s / 0.002)), 0, 0.04);
	}
}

static void wood(double t, double f, double vel, double pan)
{
	int n = (int)(0.15 * SR), at = (int)(t * SR);
	for (int i = 0; i < n; i++)
	{
		double s = (double)i / SR;
		put(at + i, vel * (1 - exp(-s / 0.0006)) * (sin(2 * M_PI * f * s) * exp(-s / 0.018) + 0.4 * sin(2 * M_PI * f * 1.51 * s) * exp(-s / 0.008)), pan, 0.3);
	}
}

/* ---- the room and the file ---- */
typedef struct { double b[4000]; int n, i; double lp; } Line;
static double comb(Line *c, double x) { double y = c->b[c->i]; c->lp += 0.62 * (y - c->lp); c->b[c->i] = x + 0.80 * c->lp; if (++c->i >= c->n) c->i = 0; return y; }
static double allp(Line *c, double x) { double y = c->b[c->i], o = y - x; c->b[c->i] = x + 0.5 * y; if (++c->i >= c->n) c->i = 0; return o; }

static void room(double *in, int spread, double *out, double gain)
{
	static const int cn[8] = { 1215, 1293, 1390, 1476, 1548, 1623, 1695, 1760 }, an[4] = { 605, 480, 371, 245 };
	static Line c[8], a[4];
	memset(c, 0, sizeof(c)); memset(a, 0, sizeof(a));
	for (int k = 0; k < 8; k++) c[k].n = cn[k] + spread;
	for (int k = 0; k < 4; k++) a[k].n = an[k] + spread;
	for (int pass = 0; pass < 2; pass++)
		for (int i = 0; i < N; i++)
		{
			double y = 0, x = in[i] * 0.09;
			for (int k = 0; k < 8; k++) y += comb(&c[k], x);
			for (int k = 0; k < 4; k++) y = allp(&a[k], y);
			if (pass) out[i] += y * gain;
		}
}

static void save(const char *path, double level, int fixed)
{
	double sum = 0, peak = 0, g;
	room(wetL, 0, dryL, 1); room(wetR, 23, dryR, 1);
	for (int i = 0; i < N; i++) { sum += dryL[i] * dryL[i] + dryR[i] * dryR[i]; peak = fmax(peak, fmax(fabs(dryL[i]), fabs(dryR[i]))); }
	g = fixed ? level : level / sqrt(sum / (2.0 * N));
	fprintf(stderr, "%s: %.2f s, peak %.1f dBFS\n", path, (double)N / SR, 20 * log10(peak * g));
	FILE *f = fopen(path, "wb");
	if (!f) { perror(path); exit(1); }
	uint32_t bytes = (uint32_t)N * 4, v; uint16_t h;
#define W32(x) (v = (x), fwrite(&v, 4, 1, f))
#define W16(x) (h = (x), fwrite(&h, 2, 1, f))
	fwrite("RIFF", 1, 4, f); W32(36 + bytes); fwrite("WAVEfmt ", 1, 8, f); W32(16); W16(1); W16(2); W32(SR); W32(SR * 4); W16(4); W16(16);
	fwrite("data", 1, 4, f); W32(bytes);
	for (int i = 0; i < N; i++)
		for (int c = 0; c < 2; c++)
		{
			double x = (c ? dryR[i] : dryL[i]) * g;
			if (fabs(x) > 0.7) x = copysign(0.7 + 0.3 * tanh((fabs(x) - 0.7) / 0.3), x);
			int16_t s = (int16_t)lrint(x * 32767 + (rnd() + rnd()) * 0.5);
			fwrite(&s, 2, 1, f);
		}
	fclose(f);
}

/* ---- notes ---- */
static double at8(double bar, double e)	/* an eighth's time */
{
	int k = (int)floor(e);
	double fr = e - k, late = (k & 1) ? swing : 0;
	return (bar * 4 + (k + late) / 2 + fr / 2) * beat;
}

typedef void (*Lead)(double t, int m, double len, double vel, int from);

/* "C5:2 -:1 F#5:3": a note and its eighths */
static void tune(const char *s, double bar, Lead play, int shift, double vel)
{
	static const int st[7] = { 9, 11, 0, 2, 4, 5, 7 };
	double e = 0;
	int from = 0;
	while (*s)
	{
		if (*s == ' ' || *s == '|') { s++; continue; }
		int m = 0;
		if (*s == '-') s++;
		else
		{
			m = st[*s++ - 'A'];
			if (*s == '#') { m++; s++; } else if (*s == 'b') { m--; s++; }
			m += 12 * (*s++ - '0' + 1) + shift;
		}
		double d = strtod(s + 1, (char **)&s);
		if (m)
		{
			/* (nobody plays every note alike) */
			double v = vel * (fmod(e, 8) == 0 ? 1.08 : fmod(e, 2) == 0 ? 1 : 0.86) * (1 + 0.05 * rnd());
			play(at8(bar, e) + 0.005 * rnd() + 0.006, m, d * beat / 2 * 0.92, v, from);
		}
		from = m;
		e += d;
	}
	if (fmod(e, 8) != 0) { fprintf(stderr, "a bar of the tune is not full: %g eighths\n", e); exit(1); }
}

static void l_kal(double t, int m, double len, double v, int from) { (void)len; (void)from; bar_(t, m, v, -0.08, 0.35, KALIMBA, 4, 0.25); }
static void l_mar(double t, int m, double len, double v, int from) { (void)len; (void)from; bar_(t, m, v, 0.12, 0.28, MARIMBA, 3, 0.18); }
static void l_bell(double t, int m, double len, double v, int from) { (void)len; (void)from; bar_(t, m, v, 0.08, 0.75, BELL, 4, 0.04); }
static void l_ep(double t, int m, double len, double v, int from) { (void)from; epiano(t, m, len, v, 0.05, 0.4); }
static void l_whi(double t, int m, double len, double v, int from) { whistle(t, m, from && abs(from - m) < 5 ? from : 0, len, v, 0.05, 0.5); }

typedef struct { int root; int n[4]; } Chord;	/* bass note, the hand's notes */

/* ---- A: "Slow Peel", a lazy kalimba tune in F ---- */
static void slowPeel(void)
{
	static const Chord A[8] = { { 41, { 57, 60, 64, 67 } }, { 38, { 57, 60, 65, 69 } }, { 46, { 57, 62, 65, 69 } }, { 36, { 58, 62, 65, 67 } },
		{ 45, { 55, 60, 64, 67 } }, { 38, { 57, 60, 65, 69 } }, { 43, { 58, 62, 65, 69 } }, { 36, { 58, 62, 64, 69 } } };
	static const Chord B[8] = { { 46, { 57, 62, 65, 69 } }, { 45, { 55, 60, 64, 67 } }, { 43, { 58, 62, 65, 69 } }, { 41, { 57, 60, 64, 67 } },
		{ 46, { 57, 62, 65, 69 } }, { 46, { 55, 61, 65, 70 } }, { 45, { 55, 60, 64, 67 } }, { 36, { 58, 62, 64, 67 } } };
	static const char *a1 = "-:1 C5:1 F5:1 G5:1 A5:2 G5:1 F5:1 | D5:3 F5:1 C5:2 -:2 | -:1 D5:1 F5:1 A5:1 G5:2 F5:1 D5:1 | G5:3 F5:1 G5:2 -:2 |"
		"-:1 E5:1 G5:1 A5:1 C6:2 A5:1 G5:1 | A5:3 F5:1 D5:2 -:2 | -:1 D5:1 F5:1 G5:1 A5:1 G5:1 F5:1 D5:1 |";
	static const char *enda = "C5:2 D5:2 G4:2 -:2", *endb = "E5:2 G5:2 F5:2 -:2";
	static const char *b1 = "D6:4 C6:2 A5:2 | C6:3 G5:3 -:2 | Bb5:3 A5:1 G5:2 F5:2 | A5:6 -:2 | D6:3 C6:1 A5:2 F5:2 | Db6:4 Bb5:2 G5:2 | A5:2 C6:2 G5:2 E5:2 | G5:5 -:3";
	const int bars = 32;
	beat = 60.0 / 86; swing = 0.26; N = (int)(bars * 4 * beat * SR);
	for (int b = 0; b < bars; b++)
	{
		int sec = b / 8;
		const Chord *c = (sec == 2 ? B : A) + b % 8;
		/* the hand: on 1, and lightly between */
		double hits[3] = { 0, 3, 5 };
		for (int h = 0; h < 3; h++)
			for (int k = 0; k < 4; k++)
				epiano(at8(b, hits[h]) + k * 0.011, c->n[k], (h == 0 ? 1.2 : 0.5) * beat, h == 0 ? 0.13 : 0.075, -0.2 + k * 0.12, 0.3);
		if (sec) for (int k = 1; k < 4; k++) pad(at8(b, 0), c->n[k], 4 * beat, sec == 2 ? 0.085 : 0.05, 0, 0.5);
		bass(at8(b, 0), c->root, 1.3 * beat, 0.34);
		bass(at8(b, 3), c->root, 0.4 * beat, 0.17);
		bass(at8(b, 5), c->root + (c->root < 42 ? 7 : -5), 1.1 * beat, 0.24);
		for (int e = 0; e < 8; e++) shaker(at8(b, e), (e & 1 ? 0.13 : 0.07) * (sec ? 1 : 0.7), e & 1 ? 0.035 : 0.02, 0.3);
		thump(at8(b, 0), 0.24); if (sec) thump(at8(b, 5), 0.13);
		wood(at8(b, 2), 1050, 0.05, -0.35); wood(at8(b, 6), 1050, 0.06, -0.35);
		if (b % 8 == 7) wood(at8(b, 7), 1400, 0.04, -0.3);
	}
	for (int s = 0; s < 4; s++)
	{
		if (s == 2) { tune(b1, 16, l_ep, 0, 0.23); tune(b1, 16, l_bell, 0, 0.09); continue; }
		tune(a1, s * 8, l_kal, 0, 0.34);
		tune(s == 0 ? enda : endb, s * 8 + 7, l_kal, 0, 0.34);
		if (s == 3) { tune(a1, 24, l_mar, -12, 0.12); tune(endb, 31, l_mar, -12, 0.12); }
	}
	/* small answers in the gaps */
	static const char *fill = "-:6 C6:1 F6:1", *fill2 = "-:6 A5:1 C6:1";
	for (int s = 1; s < 4; s += 2) { tune(fill, s * 8 + 1, l_bell, 0, 0.085); tune(fill2, s * 8 + 3, l_bell, 0, 0.085); tune(fill, s * 8 + 5, l_bell, 0, 0.085); }
}

/* ---- B: "Under the Leaves", wide and quiet, in E flat ---- */
static void underLeaves(void)
{
	static const Chord A[8] = { { 39, { 58, 62, 65, 67 } }, { 36, { 58, 62, 63, 67 } }, { 44, { 55, 60, 63, 67 } }, { 46, { 56, 60, 63, 65 } },
		{ 43, { 58, 62, 63, 67 } }, { 44, { 55, 60, 63, 70 } }, { 41, { 56, 60, 63, 67 } }, { 46, { 56, 60, 63, 65 } } };
	static const Chord B[8] = { { 44, { 55, 60, 63, 67 } }, { 43, { 58, 62, 65, 70 } }, { 41, { 56, 60, 63, 67 } }, { 39, { 58, 62, 65, 67 } },
		{ 44, { 55, 60, 63, 67 } }, { 43, { 58, 62, 65, 70 } }, { 36, { 58, 62, 63, 67 } }, { 46, { 56, 60, 63, 65 } } };
	static const char *a1 = "-:2 Bb5:2 -:1 G5:1 F5:2 | Eb5:4 -:4 | -:2 C6:2 -:1 Bb5:1 G5:2 | F5:4 -:4 | -:2 Bb5:2 Eb6:2 D6:2 | C6:4 G5:2 -:2 | -:2 Ab5:2 G5:1 F5:1 Eb5:2 | F5:6 -:2";
	static const char *b1 = "C6:4 Eb6:4 | D6:3 Bb5:5 | Ab5:4 C6:4 | Bb5:6 -:2 | C6:4 G5:4 | Bb5:3 F5:5 | Eb5:4 G5:4 | F5:6 -:2";
	static const int arp[8] = { 0, 2, 1, 3, 2, 1, 3, 2 };
	const int bars = 24;
	beat = 60.0 / 74; swing = 0; N = (int)(bars * 4 * beat * SR);
	for (int b = 0; b < bars; b++)
	{
		int sec = b / 8;
		const Chord *c = (sec == 1 ? B : A) + b % 8;
		for (int k = 0; k < 4; k++) pad(at8(b, 0), c->n[k], 4 * beat, 0.13, 0, 0.6);
		pad(at8(b, 0), c->root + 12, 4 * beat, 0.10, 0, 0.3);
		bass(at8(b, 0), c->root, 3 * beat, 0.22);
		if (b & 1) bass(at8(b, 6), c->root, 0.8 * beat, 0.12);
		for (int e = 0; e < 8; e++)
			epiano(at8(b, e) + 0.006 * rnd() + 0.006, c->n[arp[e]] + (sec == 1 && e % 4 == 3 ? 12 : 0), 0.9 * beat, 0.085 + 0.02 * (e == 0) + 0.012 * rnd(), e & 1 ? 0.4 : -0.4, 0.55);
		if (sec) for (int e = 0; e < 4; e++) shaker(at8(b, e * 2 + 1), 0.05, 0.05, e & 1 ? 0.4 : -0.4);
		if (sec) thump(at8(b, 0), 0.13);
	}
	tune(a1, 0, l_bell, 0, 0.21);
	tune(b1, 8, l_ep, 0, 0.17); tune(b1, 8, l_bell, 0, 0.07);
	tune(a1, 16, l_bell, 0, 0.19); tune(a1, 16, l_kal, -12, 0.13);
}

/* ---- C: "Pocket Sunshine", strummed and skipping, in G ---- */
static void pocketSun(void)
{
	static const Chord A[8] = { { 43, { 59, 62, 66, 67 } }, { 47, { 57, 62, 66, 69 } }, { 36, { 59, 64, 67, 71 } }, { 38, { 57, 60, 64, 67 } },
		{ 40, { 59, 62, 64, 67 } }, { 45, { 57, 61, 64, 67 } }, { 45, { 55, 60, 64, 69 } }, { 38, { 57, 60, 62, 66 } } };
	static const Chord B[8] = { { 36, { 59, 64, 67, 71 } }, { 47, { 57, 62, 66, 69 } }, { 45, { 55, 60, 64, 67 } }, { 43, { 59, 62, 66, 67 } },
		{ 36, { 59, 64, 67, 71 } }, { 47, { 57, 62, 66, 69 } }, { 45, { 57, 61, 64, 67 } }, { 38, { 57, 60, 62, 67 } } };
	static const char *a1 = "D5:1 -:1 G5:1 -:1 B5:1 A5:1 -:1 G5:1 | F#5:2 -:1 D5:1 -:4 | E5:1 -:1 G5:1 -:1 C6:1 B5:1 -:1 G5:1 | A5:3 -:5 |"
		"B5:1 -:1 G5:1 -:1 E5:1 G5:1 -:1 B5:1 | A5:2 -:1 C#6:1 -:1 A5:1 -:2 | C6:1 B5:1 A5:1 -:1 G5:1 -:1 E5:2 |";
	static const char *enda = "F#5:1 -:1 D5:2 -:4", *endb = "A5:1 F#5:1 G5:2 -:4";
	static const char *b1 = "E5:4 D5:2 B4:2 | D5:6 -:2 | C5:4 B4:2 A4:2 | B4:6 -:2 | E5:3 G5:1 E5:2 D5:2 | D5:4 F#5:2 A5:2 | C#5:4 B4:2 A4:2 | A4:6 -:2";
	static const char *ans = "-:5 B5:1 D6:1 -:1", *ans2 = "-:4 D6:1 -:1 A5:1 -:1";
	static const double strum[5] = { 0, 3, 4, 6, 7 };
	const int bars = 32;
	beat = 60.0 / 102; swing = 0.12; N = (int)(bars * 4 * beat * SR);
	for (int b = 0; b < bars; b++)
	{
		int sec = b / 8;
		const Chord *c = (sec == 2 ? B : A) + b % 8;
		for (int h = 0; h < 5; h++)
		{
			int up = h == 1 || h == 4;
			for (int k = 0; k < 4; k++)
				pluck(at8(b, strum[h]) + (up ? 3 - k : k) * 0.012, c->n[k] + (k < 2 ? 12 : 0), (h == 0 ? 0.9 : 0.42) * beat, (h == 0 ? 0.20 : up ? 0.10 : 0.14), -0.3 + k * 0.08, 0.25);
		}
		if (sec == 2) for (int k = 0; k < 4; k++) pad(at8(b, 0), c->n[k], 4 * beat, 0.06, 0, 0.5);
		bass(at8(b, 0), c->root, 1.2 * beat, 0.32);
		bass(at8(b, 3), c->root + (c->root < 42 ? 7 : -5), 0.4 * beat, 0.16);
		bass(at8(b, 4), c->root + (c->root < 42 ? 7 : -5), 1.2 * beat, 0.27);
		if (sec) for (int e = 0; e < 8; e++) shaker(at8(b, e), e & 1 ? 0.12 : 0.06, e & 1 ? 0.04 : 0.02, 0.35);
		wood(at8(b, 2), 900, 0.07, 0.3); wood(at8(b, 6), 900, 0.07, 0.3); if (b & 1) wood(at8(b, 7), 1250, 0.05, 0.3);
		thump(at8(b, 0), 0.2); thump(at8(b, 4), 0.14);
	}
	for (int s = 0; s < 4; s++)
	{
		if (s == 2) { tune(b1, 16, l_whi, 12, 0.13); continue; }
		tune(a1, s * 8, l_mar, 0, 0.36);
		tune(s == 0 ? enda : endb, s * 8 + 7, l_mar, 0, 0.36);
		if (s == 0) continue;
		tune(ans, s * 8 + 1, l_bell, 0, 0.09); tune(ans2, s * 8 + 3, l_bell, 0, 0.09);
	}
	tune(a1, 24, l_whi, 0, 0.06); tune(endb, 31, l_whi, 0, 0.06);
}

/* ---- the menu's own sounds, one after another, a second apart ---- */
static void cues(void)
{
	N = 9 * SR;
	bar_(0.2, 84, 0.10, 0, 0.10, MARIMBA, 3, 0.05);		/* move */
	bar_(1.5, 79, 0.22, 0, 0.25, KALIMBA, 4, 0.1); bar_(1.57, 84, 0.24, 0, 0.3, KALIMBA, 4, 0.1);	/* select */
	bar_(2.7, 79, 0.18, 0, 0.2, KALIMBA, 4, 0.1); bar_(2.77, 72, 0.18, 0, 0.2, KALIMBA, 4, 0.1);	/* back */
	bar_(3.9, 72, 0.16, 0, 0.2, MARIMBA, 3, 0.1); bar_(3.95, 79, 0.16, 0, 0.2, MARIMBA, 3, 0.1); bar_(4.0, 86, 0.15, 0, 0.2, MARIMBA, 3, 0.1);	/* pick up */
	bar_(5.1, 67, 0.26, 0, 0.2, MARIMBA, 3, 0.3); wood(5.1, 520, 0.10, 0);				/* put down */
	for (int k = 0; k < 4; k++) bar_(6.2 + k * 0.045, 72 + (int[]){ 0, 4, 7, 12 }[k], 0.13, -0.2 + k * 0.13, 0.4, KALIMBA, 4, 0.05);	/* folder */
	for (int k = 0; k < 4; k++) bar_(7.4 + k * 0.07, 72 + (int[]){ 0, 7, 12, 16 }[k], 0.17, 0, 0.6, BELL, 4, 0.05);			/* start a game */
}

int main(int argc, char **argv)
{
	if (argc != 3) { fprintf(stderr, "usage: synth <a|b|c|cues> <out.wav>\n"); return 2; }
	if (!strcmp(argv[1], "cues")) { cues(); save(argv[2], 1.0, 1); return 0; }
	switch (argv[1][0])
	{
	case 'a': slowPeel(); break;
	case 'b': underLeaves(); break;
	case 'c': pocketSun(); break;
	default: return 2;
	}
	save(argv[2], 0.085, 0);
	return 0;
}
