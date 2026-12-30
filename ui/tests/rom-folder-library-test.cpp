// Exercises the production Library scanner, metadata parser, visible rows and ROM keys.
#include "library.h"
#include "theme.h"
#include "../rnds/RndsRaster.h"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace banana { std::string themedIcon(const std::string&, const std::string& def) { return def; } }
namespace rnds { Bitmap romIcon(const std::string&) { return Bitmap(); } }
extern "C" int stbi_write_png(char const*, int, int, int, const void*, int) { return 0; }
namespace fs = std::filesystem;
using banana::Library;
static void file(const fs::path& p, const std::string& text = "fixture") {
    fs::create_directories(p.parent_path()); std::ofstream(p) << text;
}
static int system(Library& lib, const std::string& id) {
    for(int i=0;i<lib.systemCount();i++) if(lib.shelf(i).def.id==id)return i;
    assert(false);return -1;
}
static int row(Library& lib,const std::string& rel) {
    for(int i=0;i<lib.gameCount();i++)if(lib.gameAt(i).rel==rel)return i;
    assert(false);return -1;
}
int main() {
    char buf[]="/tmp/banana-rom-folder-library-XXXXXX";
    assert(mkdtemp(buf));
    fs::path root=buf,roms=root/"roms",data=root/"data"; fs::create_directories(data);
    setenv("BANANA_RUN",(root/"run").c_str(),1);
    file(root/"systems.conf","[nes]\nname = NES\next = nes\n\n[pico-8]\nname = PICO-8\next = p8 p8.png\nflat = yes\n");
    const std::string group=u8"_\uc561\uc158", nested=u8"_\uace0\uc804";
    const fs::path nes=roms/"nes";
    file(nes/group/(group+".PNG"));
    file(nes/group/"First.nes"); file(nes/group/"Second.nes");
    file(nes/group/nested/"Classic.nes");file(nes/"Ordinary"/"Another.nes");
    file(nes/"Loose.nes");
    // The <gameList> and <folder> tags precede the first actual game. Its real
    // title/sortname, path and stats key must not be replaced by folder metadata.
    file(nes/"gamelist.xml","<gameList>\n<folder><path>./"+group+"</path><name>wrong folder title</name></folder>\n"
        "<!-- <game><path>./bogus.nes</path><name>wrong comment</name></game> -->\n"
        "<game id=\"first\"><path>./"+group+"/First.nes</path><name>Actual First Game</name><sortname>0001</sortname></game>\n"
        "<game><path>./"+group+"/Second.nes</path><name>Actual Second Game</name><sortname>0002</sortname></game></gameList>");
    // The marker's icon can itself have a valid ROM extension (.p8.png).
    file(roms/"pico-8"/"_Shelf.p8"/"_Shelf.p8.PNG");
    file(roms/"pico-8"/"_Shelf.p8"/"Game.p8");
    Library lib((root/"systems.conf").string(),roms.string(),data.string(),(root/"assets").string());
    lib.scan(); const int nesId=system(lib,"nes");
    assert(lib.system(nesId).games==5);
    lib.openLibrary(nesId); assert(lib.gameCount()==3);
    const int top=row(lib,group); assert(lib.isFolder(top));
    assert(lib.gameAt(top).box==(nes/group/(group+".PNG")).string());
    assert(lib.gameAt(top).folderGames==3 && lib.gameKey(top).empty());
    lib.launch(top); assert(lib.pendingLaunch()<0);
    lib.toggleGameFav(top);assert(!lib.favouritesChanged());
    assert(lib.openFolder(top)==0);
    assert(lib.gameCount()==3 && lib.libraryPath()==std::string("NES / ")+group.substr(1));
    const int first=row(lib,group+"/First.nes"), second=row(lib,group+"/Second.nes");
    assert(first<second && lib.game(first).title=="Actual First Game");
    assert(lib.gameKey(first)=="nes/"+group+"/First.nes");
    lib.launch(first);assert(lib.pendingLaunch()==first);lib.clearLaunch();
    lib.recordPlay(first,15);lib.toggleGameFav(first);
    const int sub=row(lib,group+"/"+nested);assert(lib.openFolder(sub)==0);
    assert(lib.gameCount()==1 && lib.gameKey(0)=="nes/"+group+"/"+nested+"/Classic.nes");
    const int back=lib.backLibrary();assert(lib.gameAt(back).rel==group+"/"+nested);
    assert(lib.gameAt(lib.backLibrary()).rel==group);
    assert(lib.backLibrary()<0);
    assert(lib.resumeGame(nesId)>=0 && lib.gameAt(lib.resumeGame(nesId)).title=="Actual First Game");
    lib.arrange(); const int fav=system(lib,"favorites");lib.openLibrary(fav);
    assert(lib.gameCount()==1&&!lib.isFolder(0)&&lib.gameKey(0)=="nes/"+group+"/First.nes");
    lib.setSearch("Actual First");lib.openLibrary(lib.searchShelf());
    assert(lib.gameCount()==1&&lib.gameKey(0)=="nes/"+group+"/First.nes");
    lib.setSearch("");const int pico=system(lib,"pico-8");lib.openLibrary(pico);
    assert(lib.system(pico).games==1 && lib.gameCount()==1 && lib.isFolder(0));
    assert(lib.openFolder(0)==0&&lib.gameCount()==1&&lib.gameAt(0).rel=="_Shelf.p8/Game.p8");
    // Scan/watch the same marked nested directory even for a flat system.
    const auto watches=lib.watchDirs();
    assert(std::find(watches.begin(),watches.end(),(nes/group/nested).string())!=watches.end());
    std::cout<<"ROM_FOLDER_LIBRARY_PASS: first ROM metadata, folder artwork, nested navigation, flat collections, PICO-8 icon exclusion\n";
}
