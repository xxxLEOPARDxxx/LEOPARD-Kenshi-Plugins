#pragma once
#include <algorithm>

namespace ResearchView
{
    struct Page
    {
        int left, side, gap, header, body, queue, details, topRail, tools;
        Page(int w, int h)
        {
            gap=10;
            header=40;
            side=std::max(278,w*29/100);
            left=w-side-gap;
            body=h-header;
            queue=std::max(110,body*36/100);
            details=body-queue-gap;
            tools=584;
            topRail=w-tools;
        }
    };

    // Preserve the click veto through MyGUI's release -> click -> double click sequence.
    // Once a drag starts, returning to the press point must not select a technology.
    struct Pan
    {
        int x,y,dx,dy;
        bool down,moved;
        Pan() : x(0),y(0),dx(0),dy(0),down(false),moved(false) {}
        void begin(int px,int py) { down=true; moved=false; x=px; y=py; }
        bool move(int px,int py)
        {
            if (!down) return false;
            dx=px-x; dy=py-y;
            if (!dx && !dy) return false;
            if (!moved && dx>-5 && dx<5 && dy>-5 && dy<5) return false;
            x=px; y=py; moved=true;
            return true;
        }
        void end() { down=false; }
        bool canClick() const { return !moved; }
    };

    struct Strip
    {
        int page, slot, arrow;
        explicit Strip(int w) : arrow(30)
        {
            page = std::max(1, std::min(12, (w - 2*arrow) / 152));
            slot = (w - 2*arrow) / page;
        }
    };

    // MyGUI fonts are pixel-sized. Reserve space for two lines even at
    // minimum zoom and use the exact same pitch for all camera operations.
    struct Grid
    {
        int dx,dy,bw,bh;
        Grid(double zoom,bool icons)
        {
            dx=96+int((icons ? 350 : 286)*zoom+.5);
            dy=40+int(64*zoom+.5);
            bw=dx-48; bh=dy-16;
        }
        double width(int cols) const { return std::max(0.,double(cols)*dx-48); }
        double height(int rows) const { return std::max(0.,double(rows)*dy-16); }
    };

    // The rendered region has a small margin around the viewport. Within it
    // pan translates the layers without rebinding a single pooled card.
    struct Region
    {
        enum { PadX=240, PadY=144 };
        int x,y;
        Region() : x(0), y(0) {}
        void reset(int left,int top) { x=left; y=top; }
        bool covers(int left,int top) const
        {
            return left>=x-PadX && left<=x+PadX && top>=y-PadY && top<=y+PadY;
        }
    };

    struct Route
    {
        int x[6],y[6],last;
        Route(const Grid& g,int sourceX,int sourceY,int targetX,int targetY)
        {
            x[0]=sourceX+g.bw; y[0]=sourceY+g.bh/2;
            x[1]=x[0]+24; y[1]=y[0];
            if (sourceX+g.dx==targetX)
            {
                last=3;
                x[2]=x[1];
            }
            else
            {
                // A direct line could disappear under intervening cards.
                // Travel between rows, also for reversed or cyclic mod links.
                last=5;
                x[2]=x[1]; x[3]=x[4]=targetX-24;
                y[2]=y[3]=sourceY+(targetY<sourceY ? -8 : g.bh+8);
            }
            x[last]=targetX;
            y[last-1]=y[last]=targetY+g.bh/2;
        }
    };

    struct Camera
    {
        double x, y, zoom;
        Camera() : x(0), y(0), zoom(1) {}
        void zoomAt(double z, int px, int py,bool icons)
        {
            z = std::max(.45, std::min(1.5, z));
            const Grid before(zoom,icons), after(z,icons);
            x = px + (x-px)*after.dx/before.dx;
            y = py + (y-py)*after.dy/before.dy;
            zoom = z;
        }

        static double limit(double offset, double extent, int available)
        {
            // Only Fit recentres. A small tree must still follow the pointer.
            const double keep=std::min(56.,std::min(extent,double(available)*.5));
            return std::min(available-keep, std::max(keep-extent, offset));
        }

        void clamp(int cols, int rows, int width, int height, bool icons)
        {
            const Grid g(zoom,icons);
            x=limit(x,g.width(cols),width);
            y=limit(y,g.height(rows),height);
        }

        void fit(int cols, int rows, int width, int height, bool icons)
        {
            // Fixed pixel gutters mean a simple scale ratio no longer fits.
            int low=45, high=100;
            while (low<high)
            {
                const int mid=(low+high+1)/2;
                const Grid g(mid/100.,icons);
                if (g.width(cols)<=width-20 && g.height(rows)<=height-20) low=mid;
                else high=mid-1;
            }
            zoom=low/100.;
            const Grid g(zoom,icons);
            x=std::max(10.,(width-g.width(cols))/2);
            y=std::max(10.,(height-g.height(rows))/2);
            clamp(cols,rows,width,height,icons);
        }
    };
}
