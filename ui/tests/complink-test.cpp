// the companion export's file and the RetroAchievements block read from it (complink.h, bcomp.h): a producer in this
// process stands in for BananaFront
#include "complink.h"
#include "bcomp.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <unistd.h>

static int fails;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); fails++; } } while (0)

int main()
{
	char path[256];
	snprintf(path, sizeof path, "%s/complink-test-%d.shm", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp", (int)getpid());
	banana::CompLink link;
	CHECK(link.create(path));
	CHECK(!link.attached());
	bcomp_producer p;
	CHECK(bcomp_attach(&p, path) == 0);
	bcomp_publish(&p);
	CHECK(link.attached());

	bcomp_ra ra;
	CHECK(!link.ra(ra));	// nothing said yet
	bcomp_ra_begin(&p);
	p.shm->ra.state = BCOMP_RA_ACTIVE;
	p.shm->ra.game_id = 515;
	strcpy(p.shm->ra.rp, "Lv 23, Viridian Forest");
	bcomp_ra_push(&p, BCOMP_EV_UNLOCK, 4242, "", "First Steps");
	bcomp_ra_end(&p);
	CHECK(link.ra(ra) && ra.game_id == 515 && std::string(ra.rp) == "Lv 23, Viridian Forest" && ra.ev_head == 1);

	bcomp_detach(&p);
	link.close();
	CHECK(access(path, F_OK) != 0);		// removed with the link
	if (fails) { fprintf(stderr, "%d failed\n", fails); return 1; }
	puts("complink-test: all passed");
	return 0;
}
