#include "../src/mobile.h"
#include <QDebug>
#define REQUIRE(test) do { if (!(test)) qFatal("Failed: %s", #test); } while (0)

int main() {
    REQUIRE(maxEdge(1080, "Physical size: 1080x2400") == 2400);
    REQUIRE(maxEdge(1080, "Physical size: 3200x1440") == 2400);
    REQUIRE(maxEdge(1080, "Physical size: 1080x2400\nOverride size: 720x1600") == 1600);
    REQUIRE(maxEdge(720, "1080x1920") == 1280);
    REQUIRE(maxEdge(1080, "") == 1920);
    Profile p;
    auto a = androidArgs(p,1920,"TEST","Clip 1");
    REQUIRE(a.contains("--serial=TEST") && a.contains("--max-fps=60"));
    REQUIRE(a.contains("--record=Clip 1.mkv") && a.contains("--max-size=1920"));
    REQUIRE(a.contains("--no-clipboard-autosync") && !a.contains("--turn-screen-off"));
    p.screenOff = p.clipboard = true;
    auto enabled = androidArgs(p,1920,"TEST",{});
    REQUIRE(!enabled.contains("--no-clipboard-autosync") && enabled.contains("--turn-screen-off"));
    p.uhid = true;
    auto physical = androidArgs(p,1920,"TEST",{});
    REQUIRE(physical.contains("--mouse=uhid") && physical.contains("--keyboard=uhid"));
    REQUIRE(!a.contains("--mouse=uhid") && !a.contains("--keyboard=uhid"));
    auto i = airplayArgs(p,"1234","Test");
    REQUIRE(i.contains("1920x1080") && i.contains("60") && i.contains("-mp4"));
    REQUIRE(i.contains("-pin") && i.contains("1234"));
    REQUIRE(i.contains("wasapisink") && !i.contains("-avdec"));
    auto fallback = airplayArgs(p,"1234","Test",true);
    REQUIRE(fallback.contains("-avdec") && fallback.contains("0") && !fallback.contains("wasapisink"));
    REQUIRE(fallback.contains("1234") && fallback.contains("-mp4") && fallback.contains("1920x1080"));
    p.height = 720;
    p.fps = 30;
    p.audio = false;
    p.control = false;
    a = androidArgs(p,1280,"TEST",{});
    REQUIRE(a.contains("--no-control") && a.contains("--no-audio") && a.contains("--max-fps=30"));
    REQUIRE(!a.contains("--mouse=uhid") && !a.contains("--keyboard=uhid"));
    REQUIRE(!a.join(" ").contains("--record"));
    i = airplayArgs(p,"4567",{});
    REQUIRE(i.contains("1280x720") && i.contains("30") && !i.contains("-mp4"));
    REQUIRE(usbError("error: device unauthorized").contains("acepta"));
}
