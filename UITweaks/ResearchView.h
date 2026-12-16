#pragma once
#include <algorithm>

namespace ResearchView
{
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
            if (extent <= available) return (available-extent)/2;
            return std::min(10., std::max(available - extent - 10., offset));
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
            x = y = 10;
            clamp(cols,rows,width,height,icons);
        }
    };
}
