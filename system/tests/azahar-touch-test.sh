#!/bin/sh
# Exercise Azahar's patched ScaleTouch on both DDS panels without Qt or the handheld.
set -eu
cd "$(dirname "$0")/../.."
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT

cat > "$T/test.cpp" <<'CPP'
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <utility>
using u32 = uint32_t;
using qreal = double;
int qRound(double x) { return static_cast<int>(std::round(x)); }
struct QPointF {
    double px, py;
    double x() const { return px; }
    double y() const { return py; }
};
namespace Frontend { enum class WindowSystemType { EGLFS, Other }; }
struct GRenderWindow {
    struct { Frontend::WindowSystemType type; } window_info;
    struct { u32 width, height; } layout;
    const auto& GetFramebufferLayout() const { return layout; }
    qreal windowPixelRatio() const { return 2; }
    std::pair<u32, u32> ScaleTouch(QPointF pos) const;
};
CPP
awk '
    /^ std::pair<u32, u32> GRenderWindow::ScaleTouch/ { found = 1 }
    found && /^@@/ { exit }
    found && /^[ +]/ { print substr($0, 2) }
    END { if (!found) exit 1 }
' buildroot/package/azahar-rf/0010-DDS-EGLFS-direct-launch.patch >> "$T/test.cpp"
cat >> "$T/test.cpp" <<'CPP'
}
int main() {
    for (u32 h : {960u, 1200u}) {
        GRenderWindow w{{Frontend::WindowSystemType::EGLFS}, {720, h}};
        for (u32 x : {0u, 100u, 719u}) {
            for (u32 y : {0u, h / 3, h - 1}) {
                // Both the kernel touch axes and the scanout are inverted.
                const u32 physical_x = 719 - x, physical_y = h - 1 - y;
                const auto p = w.ScaleTouch({double(x), double(y)});
                assert(p.first == 719 - physical_x && p.second == h - 1 - physical_y);
            }
        }
        auto p = w.ScaleTouch({-10, double(h + 10)});
        assert(p.first == 0 && p.second == h - 1);
    }
    GRenderWindow other{{Frontend::WindowSystemType::Other}, {720, 960}};
    auto p = other.ScaleTouch({100, 200});
    assert(p.first == 200 && p.second == 400);
}
CPP
${CXX:-c++} -std=c++17 -Wall -Wextra -Werror "$T/test.cpp" -o "$T/test"
"$T/test"
echo "azahar-touch-test: ok"
