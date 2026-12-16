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
    c.fit(2,2,1000,470,true);
    const double centerX=c.x, centerY=c.y;
    c.x+=50; c.y-=50;
    c.clamp(2,2,1000,470,true);
    assert(c.x==centerX+50 && c.y==centerY-50);
    c.x=1e6; c.y=-1e6;
    c.clamp(2,2,1000,470,true);
    assert(c.x<=1000-48 && c.y>=48-(2*78-10));
    c.fit(2,2,1000,470,true);
    assert(c.x==centerX && c.y==centerY);
    c.fit(0,0,50,0,false);
    assert(c.zoom > 0);
    for (int w=480; w<=4096; ++w)
    {
        ResearchView::Strip strip(w);
        assert(strip.page > 0 && strip.page <= 12);
        assert(strip.slot >= 90 && strip.page * strip.slot + 2 * strip.arrow <= w);
    }
    ResearchView::Pan pan;
    pan.begin(500,300);
    assert(!pan.move(502,303) && pan.canClick());
    assert(pan.move(506,302) && !pan.canClick());
    assert(pan.dx==6 && pan.dy==2);
    assert(pan.move(500,300) && pan.dx==-6 && !pan.canClick());
    pan.end();
    assert(!pan.canClick() && !pan.move(800,800));
    pan.begin(0,0);
    pan.end();
    assert(pan.canClick());
    for (int w=840;w<4800;w+=17)
    for (int h=350;h<2500;h+=11)
    {
        ResearchView::Page p(w,h);
        assert(p.left>=480 && p.side>=270 && p.left+p.gap+p.side==w);
        assert(p.body+p.header==h && p.details+p.queue+p.gap==p.body);
        assert(p.details>=140 && p.queue>=105);
        assert(p.topRail>=180 && p.topRail+p.tools==w);
    }
}
