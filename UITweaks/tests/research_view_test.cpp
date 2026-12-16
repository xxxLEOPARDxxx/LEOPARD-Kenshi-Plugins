#include "../ResearchView.h"
#include <cassert>
#include <cmath>

int main()
{
    ResearchView::Camera c;
    c.fit(4,4,1000,470,false);
    assert(c.zoom <= 1.0 && c.zoom >= .45);
    assert(c.x >= 0 && c.y >= 0);
    c.fit(900,2000,840,380,false);
    assert(c.zoom >= .45 && c.x >= 0 && c.y >= 0);
    const double graphX = (175 - c.x) / c.zoom, graphY = (150 - c.y) / c.zoom;
    c.zoomAt(1.0,175,150);
    assert(std::abs(c.x + graphX - 175) < .001 && std::abs(c.y + graphY - 150) < .001);
    c.x = -1000000; c.y = 1000000;
    c.clamp(6,7,710,320,true);
    assert(c.x < 0 && c.y >= 0 && c.y < 320);
    c.zoomAt(100,0,0);
    assert(c.zoom <= 1.5);
    c.fit(1,1,1000,470,true);
    assert(c.x > 0 && c.y > 0);
    c.fit(0,0,50,0,false);
    assert(c.zoom > 0);
    for (int w=480; w<=4096; ++w)
    {
        ResearchView::Strip strip(w);
        assert(strip.page > 0 && strip.page <= 12);
        assert(strip.slot >= 90 && strip.page * strip.slot + 2 * strip.arrow <= w);
    }
}
