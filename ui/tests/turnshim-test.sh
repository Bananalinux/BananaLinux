#!/bin/sh
# banana-turnshim.so (run-retroarch preloads it on the RG DDS) in front of a stand-in EGL/GL library that lacks one
# GL function: nothing can be turned then, but every glBindFramebuffer, the screen's (0) and a framebuffer's own,
# still has to reach the driver. Needs a C compiler and libdrm's headers (as the shim itself).
set -eu
here=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
cat > "$tmp/stub.c" <<'C'
#include <stdio.h>
#include <string.h>
typedef void *P; typedef unsigned U;
U eglMakeCurrent(P d, P a, P b, P c) { (void)d; (void)a; (void)b; (void)c; return 1; }
U eglSwapBuffers(P d, P s) { (void)d; (void)s; return 1; }
U eglDestroyContext(P d, P c) { (void)d; (void)c; return 1; }
U eglQuerySurface(P d, P s, int a, int *v) { (void)d; (void)s; (void)a; *v = 0; return 1; }
U eglQueryContext(P d, P c, int a, int *v) { (void)d; (void)c; (void)a; *v = 0; return 1; }
U eglChooseConfig(P d, const int *a, P *c, int n, int *m) { (void)d; (void)a; (void)c; (void)n; *m = 0; return 1; }
P eglCreateContext(P d, P c, P s, const int *a) { (void)d; (void)c; (void)s; (void)a; return 0; }
P eglGetCurrentContext(void) { return 0; }
P eglGetCurrentSurface(int w) { (void)w; return 0; }
/* (the driver's own function behind the name, as a real one hands out: the name itself is the shim's) */
static void bind(U t, U fb) { (void)t; printf("bind %u\n", fb); fflush(stdout); }
void glBindFramebuffer(U t, U fb) { bind(t, fb); }
static void other(void) {}
typedef void (*fn)(void);
fn eglGetProcAddress(const char *n)
{
	if (!strcmp(n, "glBindFramebuffer")) return (fn)bind;
	if (!strcmp(n, "glDrawArrays")) return 0;	/* the one this driver lacks */
	return other;
}
C
cat > "$tmp/app.c" <<'C'
void glBindFramebuffer(unsigned t, unsigned fb);
int main(void) { glBindFramebuffer(0x8D40, 5); glBindFramebuffer(0x8D40, 0); return 0; }
C
${CC:-cc} -shared -fPIC -o "$tmp/libstub.so" "$tmp/stub.c"
${CC:-cc} -o "$tmp/app" "$tmp/app.c" -L"$tmp" -lstub -Wl,-rpath,"$tmp"
${CC:-cc} $(pkg-config --cflags libdrm) -O2 -Wall -Wextra -shared -fPIC -o "$tmp/turnshim.so" "$here/src/turnshim.c" \
    $(pkg-config --libs libdrm) -ldl
[ "$(timeout 10 "$tmp/app" | paste -sd ' ' -)" = "bind 5 bind 0" ] || { echo "FAIL turnshim: the stand-in itself"; exit 1; }
got=$(LD_PRELOAD="$tmp/turnshim.so" timeout 10 "$tmp/app" 2>/dev/null | paste -sd ' ' -)
[ "$got" = "bind 5 bind 0" ] || { echo "FAIL turnshim: with a GL function missing, the binds that reached the driver: '$got'"; exit 1; }
echo "turnshim: all passed"
