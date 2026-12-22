// The Wi-Fi scripts' output as the networks page reads it: a name with spaces at its ends is the same name in the list
// of networks and in the state of the connection (or the one joined is never seen as joined).
#include "wifi.h"
#include <cstdio>
using namespace banana;

static int fails = 0;
#define CHECK(x, ...) do { if (!(x)) { fails++; fprintf(stderr, "FAIL " __VA_ARGS__); fprintf(stderr, "\n"); } } while (0)

int main()
{
	auto nets = wifi::parseScan("bssid / frequency / signal level / flags / ssid\n02:00:00:00:00:01\t2437\t-48\t[WPA2-PSK-CCMP][ESS]\t Cafe Net \n");
	CHECK(nets.size() == 1 && nets[0].ssid == " Cafe Net ", "the scan's name: '%s'", nets.empty() ? "" : nets[0].ssid.c_str());
	wifi::Status s = wifi::parseStatus("bssid=02:00:00:00:00:01\nssid= Cafe Net \nwpa_state=COMPLETED\nip_address=192.168.1.23\n");
	CHECK(s.connected && !nets.empty() && s.ssid == nets[0].ssid, "the connection's name: '%s'", s.ssid.c_str());
	CHECK(s.ip == "192.168.1.23", "its address: '%s'", s.ip.c_str());
	s = wifi::parseStatus("ssid=Caf\\xc3\\xa9\r\nwpa_state=COMPLETED\r\n");
	CHECK(s.connected && s.ssid == "Caf\xc3\xa9", "an escaped name, lines ending in CR LF: '%s'", s.ssid.c_str());
	fprintf(stderr, "%s: %d failed\n", fails ? "FAIL" : "ok", fails);
	return fails ? 1 : 0;
}
