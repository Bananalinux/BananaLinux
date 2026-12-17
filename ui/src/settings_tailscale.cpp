// Network > Tailscale. The helper owns the daemon, so a game or a closed menu doesn't end the connection.
#include "settings.h"
#include "settings_draw.h"
#include "json.h"
#include <cstdlib>
#include <arpa/inet.h>

namespace banana
{
	void Settings::tsRun(const char* action)
	{
		if (tsJob.running()) return;
		tsNext = 0;
		const char* tool = getenv("BANANA_TAILSCALE");
		tsJob.start(std::string(tool ? tool : "/usr/libexec/banana/tailscale") + " " + action, sync);
	}

	bool Settings::updateTailscale(double t)
	{
		std::string out;
		if (!tsJob.take(out))
		{
			if (tsNext >= 0 && t >= tsNext) tsRun("status");
			return false;
		}
		JPtr j = parseJson(out);
		std::string state = j ? j->str("BackendState", "Error") : "Error";
		std::string ip, url;
		if (state == "Running")
		{
			if (const JVal* ips = j->get("TailscaleIPs"))
				for (auto& address : ips->arr)
				{
					in_addr v4;
					if (inet_pton(AF_INET, address->s.c_str(), &v4) == 1) { ip = address->s; break; }
				}
			const JVal* self = j->get("Self");
			if (self && !self->flag("Online", true)) state = "Offline";
		}
		if (state == "NeedsLogin")
		{
			url = j->str("AuthURL");
			if (url.size() > 512 || url.find("https://login.tailscale.com/") != 0) url.clear();
		}
		tsNext = state == "Off" || state.find("Error") != std::string::npos ? -1 :
			t + (state == "Running" ? 5000 : 1000);
		if (state == tsState && ip == tsIP && url == tsURL) return false;
		if (!tsURL.empty() && tsURL != url) { hsQrFor.clear(); hsQr = nullptr; }
		tsState = state;
		tsIP = ip;
		tsURL = url;
		tsConfirm = false;
		return true;
	}

	std::vector<Settings::Chip> Settings::tsChips()
	{
		std::vector<Chip> cs = { { Key::B, "B", tsConfirm ? "Cancel" : "Back" } };
		if (tsState.empty()) return cs;
		if (tsState == "Running" || tsState == "Offline" || tsState == "LogoutError")
			cs.push_back({ Key::X, "X", tsConfirm ? "Confirm" : "Sign out" });
		else if (tsState != "Off") cs.push_back({ Key::X, "X", "Try again" });
		if (!tsConfirm) cs.push_back({ Key::A, "A", tsState == "Off" ? "Connect" : "Disconnect", true });
		return cs;
	}

	Settings::Result Settings::pressTailscale(Key k)
	{
		if (k == Key::B && tsConfirm) { tsConfirm = false; return MOVED; }
		if (k == Key::B || k == Key::START)
		{
			page = LIST;
			if (!tsURL.empty()) { hsQrFor.clear(); hsQr = nullptr; }
			tsURL.clear();
			tsState.clear();
			tsIP.clear();
			if (k == Key::START) { mOpen = false; return CLOSED; }
			return MOVED;
		}
		if (tsState.empty() || tsJob.running()) return NONE;
		if (k == Key::A && !tsConfirm) tsRun(tsState == "Off" ? "up" : "down");
		else if (k == Key::X && tsState != "Off")
		{
			if (tsConfirm) tsRun("logout");
			else if (tsState == "Running" || tsState == "Offline" || tsState == "LogoutError")
			{
				tsConfirm = true;
				return MOVED;
			}
			else tsRun("up");
		}
		else return NONE;
		tsConfirm = false;
		if (!tsURL.empty()) { hsQrFor.clear(); hsQr = nullptr; }
		tsState.clear();
		tsIP.clear();
		tsURL.clear();
		return MOVED;
	}

	void Settings::renderTailscale()
	{
		SPal p = pal(light);
		std::string title = "Connecting...", help = "Check the internet connection and the clock if this takes a while.";
		if (tsState.empty()) title = "Checking...";
		else if (tsConfirm) { title = "Sign out?"; help = "Press X again to sign out. You will need your phone to connect again."; }
		else if (tsState == "Off")
		{
			title = "Off";
			help = "Connect to use your Tailscale network. On the first connection, scan the code with your phone. This handheld will reconnect at boot until you disconnect.";
		}
		else if (tsState == "Running") { title = "Connected"; help = "Disconnect keeps this handheld signed in. Sign out before giving the card to someone else."; }
		else if (tsState == "Offline") { title = "Offline"; help = "Check your network. Tailscale will reconnect when the internet is back."; }
		else if (!tsURL.empty()) { title = "Sign in"; help = "Scan the code below and approve this handheld in Tailscale. Press X for a new request if the link expires."; }
		else if (tsState == "NeedsLogin") { title = "Requesting a code"; help = "Check the internet connection and the clock. Press X to request a code again."; }
		else if (tsState == "NeedsMachineAuth") { title = "Waiting for approval"; help = "Ask your Tailscale administrator to approve this handheld."; }
		else if (tsState == "TunError") { title = "No tunnel device"; help = "The TUN driver could not start. Check your system image."; }
		else if (tsState == "CardError") { title = "Card error"; help = "Could not save the setting. Check the card and try again."; }
		else if (tsState == "LogoutError") { title = "Still signed in"; help = "Check the internet connection and try signing out again."; }
		else if (tsState == "StopError") { title = "Still running"; help = "Try disconnecting again."; }
		else if (tsState == "Stopped" || tsState.find("Error") != std::string::npos)
			{ title = "Not connected"; help = "Tailscale did not respond. Press X to try again or A to switch it off."; }

		be->beginScreen(0);
		box("screen", false, 0, 0, 640, 480);
		box("hero", false, 18, 20, 604, 436);
		icon("phone", 50, 56, 3);
		text("Tailscale", true, 17, 170, 62, p.muted, true, 1.4f);
		text(title, true, 30, 170, 88, p.ink);
		if (!tsIP.empty()) text(tsIP, true, 23, 170, 130, p.accent);
		wrapped(help, 20, 50, 196, 540, 9, p.muted);
		be->endScreen();

		be->beginScreen(1);
		box("screen", false, 0, 0, 640, 480);
		if (!tsURL.empty()) drawPairingQR(tsURL, "tailscale");
		else
		{
			box("bubble", false, 18, 14, 604, 54);
			text("Tailscale", true, 22, 38, 28, p.ink);
			wrapped("Devices allowed by your Tailscale network may reach services you turn on here, including file sharing and SSH.", 20, 38, 96, 564, 8, p.muted);
		}
		drawChips(tsChips());
		be->endScreen();
	}
}
