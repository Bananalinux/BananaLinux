// banana::detectBoard (board.h) against made-up files, as system/tests checks /usr/libexec/banana/board: the two must
// name the same board for the same files.
#include "board.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <unistd.h>

static int fails;
static std::string dir;
static std::string put(const char* name, const std::string& text)
{
	std::string p = dir + "/" + name;
	std::ofstream(p) << text;
	return p;
}
static void expect(const char* what, const std::string& board, const std::string& model, const std::string& cmdline,
	const std::string& want)
{
	std::string b = put("board", board), m = put("model", model), c = put("cmdline", cmdline);
	std::string got = banana::detectBoard(b.c_str(), m.c_str(), c.c_str(), false);
	if (got != want) { std::fprintf(stderr, "FAIL board: %s: %s, not %s\n", what, got.c_str(), want.c_str()); fails++; }
}

int main()
{
	char t[] = "/tmp/board-test.XXXXXX";
	if (!mkdtemp(t)) return 2;
	dir = t;
	expect("a one-board image", "rgdds\n", "", "", "rgdds");
	expect("the RG DS's model", "universal\n", std::string("Anbernic RG DS\0", 15), "", "rgds");
	expect("the RG DS Plus's model", "universal\n", "Anbernic RG DS Plus", "", "rgds-plus");
	expect("the RG DDS's model", "universal\n", std::string("Anbernic RG DDS\0", 16), "", "rgdds");
	expect("the RG DDS on the command line", "universal\n", "", "quiet banana.board=rgdds rootwait", "rgdds");
	expect("the RG DS Plus on the command line", "universal\n", "", "banana.board=rgds-plus", "rgds-plus");
	expect("nothing to go by", "universal\n", "", "quiet", "universal");
	for (const char* f : { "board", "model", "cmdline" }) unlink((dir + "/" + f).c_str());
	rmdir(t);
	if (!fails) std::puts("board: all passed");
	return fails ? 1 : 0;
}
