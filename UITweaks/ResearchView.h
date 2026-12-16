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

    struct Camera
    {
        double x, y, zoom;
        Camera() : x(0), y(0), zoom(1) {}
        static int pitchX(bool icons) { return icons ? 298 : 254; }
        static int pitchY(bool icons) { return icons ? 78 : 64; }

        void zoomAt(double z, int px, int py)
        {
            z = std::max(.45, std::min(1.5, z));
            x = px + (x-px)*z/zoom;
            y = py + (y-py)*z/zoom;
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
            x = limit(x, std::max(0., cols*double(pitchX(icons))-48)*zoom, width);
            y = limit(y, std::max(0., rows*double(pitchY(icons))-10)*zoom, height);
        }

        void fit(int cols, int rows, int width, int height, bool icons)
        {
            double w = std::max(1., cols*double(pitchX(icons))-48);
            double h = std::max(1., rows*double(pitchY(icons))-10);
            zoom = std::max(.45, std::min(1., std::min((width-20)/w,(height-20)/h)));
            x = std::max(10., (width-w*zoom)/2);
            y = std::max(10., (height-h*zoom)/2);
            clamp(cols,rows,width,height,icons);
        }
    };
}
