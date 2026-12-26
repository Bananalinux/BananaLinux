// banana-turnshim.so, preloaded into RetroArch on a handheld whose panels are mounted on their side (the RG DDS; see
// run-retroarch). RetroArch's KMS video knows no turned panel: it would draw sideways, in a portrait screen's shape.
// Here a panel whose connector says it is turned ("panel orientation") is shown to it with width and height swapped,
// what it draws goes to a texture of that size, and each finished frame is drawn turned onto the panel's own buffer.
// That last step has a GL context of its own, so none of RetroArch's or a core's GL state is touched.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <xf86drm.h>
#include <xf86drmMode.h>

// (the few EGL and GLES2 names used, declared here: the menu's package builds without GL's headers)
typedef void *EGLDisplay, *EGLConfig, *EGLContext, *EGLSurface;
typedef unsigned EGLBoolean;
typedef unsigned GLuint, GLenum;
typedef int GLint, GLsizei;
#define EGL_NONE 0x3038
#define EGL_CONFIG_ID 0x3028
#define EGL_WIDTH 0x3057
#define EGL_HEIGHT 0x3056
#define EGL_DRAW 0x3059
#define EGL_READ 0x305A
#define EGL_CONTEXT_CLIENT_VERSION 0x3098
#define GL_FRAMEBUFFER 0x8D40
#define GL_COLOR_ATTACHMENT0 0x8CE0
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#define GL_TEXTURE_2D 0x0DE1
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_FLOAT 0x1406
#define GL_NEAREST 0x2600
#define GL_CLAMP_TO_EDGE 0x812F
#define GL_COLOR_BUFFER_BIT 0x4000
#define GL_TRIANGLE_STRIP 5
#define GL_VERTEX_SHADER 0x8B31
#define GL_FRAGMENT_SHADER 0x8B30
#define GL_LINK_STATUS 0x8B82

// the function of this name in the library behind this one
#define NEXT(ret, name, ...) \
	static ret (*real)(__VA_ARGS__); \
	if (!real) real = (ret (*)(__VA_ARGS__))dlsym(RTLD_NEXT, #name)

void (*eglGetProcAddress(const char* name))(void);
void glBindFramebuffer(GLenum target, GLuint fb);
EGLBoolean eglMakeCurrent(EGLDisplay d, EGLSurface draw, EGLSurface read, EGLContext c);

// ---- the panels ----
static struct panel { uint32_t conn; int w, h, rot; } panels[4];	// w, h: the panel's own (portrait)
static int npanels;

static void swap_mode(drmModeModeInfo* m) { uint16_t w = m->hdisplay; m->hdisplay = m->vdisplay; m->vdisplay = w; }

static const struct panel* panel_of(int w, int h)
{
	for (int i = 0; i < npanels; i++) if (panels[i].w == w && panels[i].h == h) return &panels[i];
	return NULL;
}

static int orientation(int fd, const drmModeConnector* c)
{
	int v = 0;
	for (int i = 0; i < c->count_props; i++)
	{
		drmModePropertyPtr p = drmModeGetProperty(fd, c->props[i]);
		if (p && !strcmp(p->name, "panel orientation")) v = (int)c->prop_values[i];
		drmModeFreeProperty(p);
	}
	return v == 2 ? 270 : v == 3 ? 90 : 0;	// (the kernel's values: 2 left side up, 3 right side up)
}

drmModeConnectorPtr drmModeGetConnector(int fd, uint32_t id)
{
	NEXT(drmModeConnectorPtr, drmModeGetConnector, int, uint32_t);
	drmModeConnectorPtr c = real(fd, id);
	if (!c || !c->count_modes) return c;
	int k = 0;
	while (k < npanels && panels[k].conn != id) k++;
	if (k == npanels)
	{
		const int rot = orientation(fd, c);
		if (!rot || npanels == (int)(sizeof panels / sizeof *panels)) return c;
		panels[npanels++] = (struct panel){ id, c->modes[0].hdisplay, c->modes[0].vdisplay, rot };
	}
	for (int i = 0; i < c->count_modes; i++) swap_mode(&c->modes[i]);
	return c;
}

drmModeCrtcPtr drmModeGetCrtc(int fd, uint32_t id)
{
	NEXT(drmModeCrtcPtr, drmModeGetCrtc, int, uint32_t);
	drmModeCrtcPtr c = real(fd, id);
	if (c && c->mode_valid && panel_of(c->mode.hdisplay, c->mode.vdisplay)) swap_mode(&c->mode);
	return c;
}

int drmModeSetCrtc(int fd, uint32_t crtc, uint32_t fb, uint32_t x, uint32_t y, uint32_t* conns, int n,
	drmModeModeInfoPtr mode)
{
	NEXT(int, drmModeSetCrtc, int, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t*, int, drmModeModeInfoPtr);
	drmModeModeInfo m;
	if (mode && panel_of(mode->vdisplay, mode->hdisplay))
	{
		m = *mode;
		swap_mode(&m);
		mode = &m;
	}
	return real(fd, crtc, fb, x, y, conns, n, mode);
}

void* gbm_surface_create(void* gbm, uint32_t w, uint32_t h, uint32_t format, uint32_t flags)
{
	NEXT(void*, gbm_surface_create, void*, uint32_t, uint32_t, uint32_t, uint32_t);
	return panel_of(h, w) ? real(gbm, h, w, format, flags) : real(gbm, w, h, format, flags);
}

// ---- the picture ----
// Each GL context that draws on a panel's buffer: the texture that stands in for it, and the context that turns it
static struct target { EGLContext ctx, turn; GLuint fb, tex; int w, h, rot; } targets[4];
static __thread struct target* cur;	// the current context's

static struct
{
	EGLBoolean (*make)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
	EGLBoolean (*swap)(EGLDisplay, EGLSurface);
	EGLBoolean (*destroy)(EGLDisplay, EGLContext);
	EGLBoolean (*querySurface)(EGLDisplay, EGLSurface, GLint, GLint*);
	EGLBoolean (*queryContext)(EGLDisplay, EGLContext, GLint, GLint*);
	EGLBoolean (*chooseConfig)(EGLDisplay, const GLint*, EGLConfig*, GLint, GLint*);
	EGLContext (*create)(EGLDisplay, EGLConfig, EGLContext, const GLint*);
	EGLContext (*context)(void);
	EGLSurface (*surface)(GLint);
	void (*(*proc)(const char*))(void);
	void (*BindFramebuffer)(GLenum, GLuint);
	void (*GenFramebuffers)(GLsizei, GLuint*);
	void (*FramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
	GLenum (*CheckFramebufferStatus)(GLenum);
	void (*GenTextures)(GLsizei, GLuint*);
	void (*BindTexture)(GLenum, GLuint);
	void (*TexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*);
	void (*TexParameteri)(GLenum, GLenum, GLint);
	void (*DeleteFramebuffers)(GLsizei, const GLuint*);
	void (*DeleteTextures)(GLsizei, const GLuint*);
	void (*Viewport)(GLint, GLint, GLsizei, GLsizei);
	void (*Clear)(unsigned);
	GLuint (*CreateShader)(GLenum);
	void (*ShaderSource)(GLuint, GLsizei, const char* const*, const GLint*);
	void (*CompileShader)(GLuint);
	GLuint (*CreateProgram)(void);
	void (*AttachShader)(GLuint, GLuint);
	void (*BindAttribLocation)(GLuint, GLuint, const char*);
	void (*LinkProgram)(GLuint);
	void (*GetProgramiv)(GLuint, GLenum, GLint*);
	void (*UseProgram)(GLuint);
	void (*VertexAttribPointer)(GLuint, GLint, GLenum, unsigned char, GLsizei, const void*);
	void (*EnableVertexAttribArray)(GLuint);
	void (*DrawArrays)(GLenum, GLint, GLsizei);
} gl;

static int load(void)
{
	static int ok;	// 1 ready, -1 something missing
	if (ok) return ok > 0;
	ok = 1;
#define EGLF(f, name) if (!(*(void**)&gl.f = dlsym(RTLD_NEXT, name))) ok = -1
	EGLF(make, "eglMakeCurrent"); EGLF(swap, "eglSwapBuffers"); EGLF(destroy, "eglDestroyContext");
	EGLF(querySurface, "eglQuerySurface"); EGLF(queryContext, "eglQueryContext");
	EGLF(chooseConfig, "eglChooseConfig"); EGLF(create, "eglCreateContext");
	EGLF(context, "eglGetCurrentContext"); EGLF(surface, "eglGetCurrentSurface"); EGLF(proc, "eglGetProcAddress");
	if (ok < 0) return 0;
#define GLF(f) if (!(*(void**)&gl.f = (void*)gl.proc("gl" #f))) ok = -1
	GLF(BindFramebuffer); GLF(GenFramebuffers); GLF(FramebufferTexture2D); GLF(CheckFramebufferStatus);
	GLF(GenTextures); GLF(BindTexture); GLF(TexImage2D); GLF(TexParameteri); GLF(DeleteFramebuffers);
	GLF(DeleteTextures); GLF(Viewport); GLF(Clear); GLF(CreateShader); GLF(ShaderSource); GLF(CompileShader);
	GLF(CreateProgram); GLF(AttachShader); GLF(BindAttribLocation); GLF(LinkProgram); GLF(GetProgramiv);
	GLF(UseProgram); GLF(VertexAttribPointer); GLF(EnableVertexAttribArray); GLF(DrawArrays);
	if (ok < 0) fprintf(stderr, "banana-turnshim: a GL function is missing: the picture stays on its side\n");
	return ok > 0;
}

// the turning context's program and corners, once: they are its only state, so they stay bound
static int turn_setup(int rot)
{
	static const char* vs = "attribute vec2 p; attribute vec2 t; varying vec2 v;"
		"void main() { v = t; gl_Position = vec4(p, 0.0, 1.0); }";
	static const char* fs = "precision mediump float; varying highp vec2 v; uniform sampler2D s;"
		"void main() { gl_FragColor = vec4(texture2D(s, v).rgb, 1.0); }";
	static const float r90[] = { -1, -1, 1, 0, 1, -1, 1, 1, -1, 1, 0, 0, 1, 1, 0, 1 };
	static const float r270[] = { -1, -1, 0, 1, 1, -1, 0, 0, -1, 1, 1, 1, 1, 1, 1, 0 };
	const float* q = rot == 90 ? r90 : r270;
	GLuint v = gl.CreateShader(GL_VERTEX_SHADER), f = gl.CreateShader(GL_FRAGMENT_SHADER), p = gl.CreateProgram();
	gl.ShaderSource(v, 1, &vs, NULL); gl.CompileShader(v);
	gl.ShaderSource(f, 1, &fs, NULL); gl.CompileShader(f);
	gl.AttachShader(p, v); gl.AttachShader(p, f);
	gl.BindAttribLocation(p, 0, "p"); gl.BindAttribLocation(p, 1, "t");
	gl.LinkProgram(p);
	GLint ok = 0;
	gl.GetProgramiv(p, GL_LINK_STATUS, &ok);
	gl.UseProgram(p);
	gl.VertexAttribPointer(0, 2, GL_FLOAT, 0, 4 * sizeof(float), q);
	gl.VertexAttribPointer(1, 2, GL_FLOAT, 0, 4 * sizeof(float), q + 2);
	gl.EnableVertexAttribArray(0); gl.EnableVertexAttribArray(1);
	return ok;
}

// the target of context c (just made current) drawing on surface s: made the first time it is seen
static struct target* target_of(EGLDisplay d, EGLSurface s, EGLContext c)
{
	struct target* t = NULL;
	for (int i = 0; i < 4; i++)
	{
		if (targets[i].ctx == c) return &targets[i];
		if (!targets[i].ctx && !t) t = &targets[i];
	}
	GLint w = 0, h = 0, id = 0, n = 0;
	gl.querySurface(d, s, EGL_WIDTH, &w); gl.querySurface(d, s, EGL_HEIGHT, &h);
	const struct panel* p = panel_of(w, h);
	if (!p || !t) return NULL;
	gl.GenTextures(1, &t->tex);
	gl.BindTexture(GL_TEXTURE_2D, t->tex);
	gl.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, h, w, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	gl.TexParameteri(GL_TEXTURE_2D, 0x2801, GL_NEAREST); gl.TexParameteri(GL_TEXTURE_2D, 0x2800, GL_NEAREST);
	gl.TexParameteri(GL_TEXTURE_2D, 0x2802, GL_CLAMP_TO_EDGE); gl.TexParameteri(GL_TEXTURE_2D, 0x2803, GL_CLAMP_TO_EDGE);
	gl.BindTexture(GL_TEXTURE_2D, 0);
	gl.GenFramebuffers(1, &t->fb);
	gl.BindFramebuffer(GL_FRAMEBUFFER, t->fb);
	gl.FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t->tex, 0);
	int ok = gl.CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	gl.Clear(GL_COLOR_BUFFER_BIT);
	EGLConfig cfg = NULL;
	gl.queryContext(d, c, EGL_CONFIG_ID, &id);
	const GLint want[] = { EGL_CONFIG_ID, id, EGL_NONE }, es2[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
	t->turn = gl.chooseConfig(d, want, &cfg, 1, &n) && n ? gl.create(d, cfg, c, es2) : NULL;
	if (ok && t->turn && gl.make(d, s, s, t->turn))
	{
		ok = turn_setup(p->rot);
		gl.BindTexture(GL_TEXTURE_2D, t->tex);
		gl.Viewport(0, 0, w, h);
	}
	else ok = 0;
	gl.make(d, s, s, c);
	if (!ok)
	{
		fprintf(stderr, "banana-turnshim: no way to turn the picture\n");
		gl.BindFramebuffer(GL_FRAMEBUFFER, 0);
		if (t->turn) gl.destroy(d, t->turn);
		gl.DeleteFramebuffers(1, &t->fb); gl.DeleteTextures(1, &t->tex);
		memset(t, 0, sizeof *t);
		return NULL;
	}
	t->ctx = c; t->w = w; t->h = h; t->rot = p->rot;
	fprintf(stderr, "banana-turnshim: %dx%d shown as %dx%d, turned by %d\n", w, h, h, w, p->rot);
	return t;
}

EGLBoolean eglMakeCurrent(EGLDisplay d, EGLSurface draw, EGLSurface read, EGLContext c)
{
	if (!load())
	{
		NEXT(EGLBoolean, eglMakeCurrent, EGLDisplay, EGLSurface, EGLSurface, EGLContext);
		return real(d, draw, read, c);
	}
	if (!gl.make(d, draw, read, c)) return 0;
	cur = c && draw ? target_of(d, draw, c) : NULL;
	return 1;
}

EGLBoolean eglDestroyContext(EGLDisplay d, EGLContext c)
{
	NEXT(EGLBoolean, eglDestroyContext, EGLDisplay, EGLContext);
	for (int i = 0; c && i < 4; i++) if (targets[i].ctx == c)
	{
		// (its texture and framebuffer go with it)
		real(d, targets[i].turn);
		if (cur == &targets[i]) cur = NULL;
		memset(&targets[i], 0, sizeof *targets);
	}
	return real(d, c);
}

EGLBoolean eglSwapBuffers(EGLDisplay d, EGLSurface s)
{
	struct target* t = cur;
	if (!t)
	{
		NEXT(EGLBoolean, eglSwapBuffers, EGLDisplay, EGLSurface);
		return real(d, s);
	}
	EGLSurface draw = gl.surface(EGL_DRAW), read = gl.surface(EGL_READ);
	if (!gl.make(d, s, s, t->turn)) return 0;
	gl.Clear(GL_COLOR_BUFFER_BIT);	// (nothing of the old frame to load back)
	gl.DrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	EGLBoolean ok = gl.swap(d, s);
	return gl.make(d, draw, read, t->ctx) && ok;
}

// "the screen" is the texture
void glBindFramebuffer(GLenum target, GLuint fb)
{
	if (load()) { gl.BindFramebuffer(target, !fb && cur ? cur->fb : fb); return; }
	// a GL function missing: nothing is turned, but every bind still reaches the driver. Dropped, RetroArch's
	// shader passes and a hardware-rendering core's own framebuffers were never bound, not only the turning
	// (never this function itself: a library's own lookup can come back to the preloaded name)
	static void (*real)(GLenum, GLuint);
	if (!real) *(void**)&real = dlsym(RTLD_NEXT, "glBindFramebuffer");
	if (!real || real == glBindFramebuffer) real = gl.BindFramebuffer;
	if (real && real != glBindFramebuffer) real(target, fb);
}
void glBindFramebufferOES(GLenum target, GLuint fb) { glBindFramebuffer(target, fb); }

void (*eglGetProcAddress(const char* name))(void)
{
	typedef void (*fn)(void);
	NEXT(fn, eglGetProcAddress, const char*);
	if (name && (!strcmp(name, "glBindFramebuffer") || !strcmp(name, "glBindFramebufferOES")))
		return (fn)glBindFramebuffer;
	return real(name);
}
