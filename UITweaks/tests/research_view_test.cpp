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
    const ResearchView::Grid before(c.zoom,true), after(1.,true);
    const double graphX=(175-c.x)/before.dx, graphY=(150-c.y)/before.dy;
    c.zoomAt(1.0,175,150,true);
    assert(std::abs(c.x + graphX*after.dx - 175) < .001 && std::abs(c.y + graphY*after.dy - 150) < .001);
    c.x = -1000000; c.y = 1000000;
    c.clamp(6,7,710,320,true);
    assert(c.x < 0 && c.y >= 0 && c.y < 320);
    c.zoomAt(100,0,0,true);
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
    assert(c.x<=1000-48 && c.y>=48-after.height(2));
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
    // Edges must run only through gutters, including backwards links and
    // cases where every intervening column is occupied.
    for (int icons=0;icons<2;++icons)
    for (int percent=45;percent<=150;++percent)
    {
        const ResearchView::Grid g(percent/100.,icons!=0);
        assert(g.bw>=176 && g.bh>=52);
        for (int sx=0;sx<=5;++sx)
        for (int tx=0;tx<=5;++tx)
        for (int ty=0;ty<4;++ty)
        {
            const ResearchView::Route path(g,sx*g.dx,g.dy,tx*g.dx,ty*g.dy);
            assert(path.x[0]==sx*g.dx+g.bw && path.x[path.last]==tx*g.dx);
            assert(path.y[0]==g.dy+g.bh/2 && path.y[path.last]==ty*g.dy+g.bh/2);
            for (int k=1;k<=path.last;++k)
            {
                const int x=path.x[k-1], y=path.y[k-1], x2=path.x[k], y2=path.y[k];
                assert(x==x2 || y==y2);
                for (int i=0;i<6;++i)
                for (int j=0;j<4;++j)
                    assert(std::max(x,x2)<=i*g.dx || std::min(x,x2)>=i*g.dx+g.bw ||
                           std::max(y,y2)<=j*g.dy || std::min(y,y2)>=j*g.dy+g.bh);
            }
        }
    }
    ResearchView::Region area;
    area.reset(3,-30);
    assert(area.covers(243,-174) && !area.covers(244,-174) && !area.covers(3,115));
    int repaints=0;
    area.reset(0,0);
    for (int step=1;step<=120;++step)
        if (!area.covers(-step*5,step*2)) { ++repaints; area.reset(-step*5,step*2); }
    assert(repaints==2);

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
