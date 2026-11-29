#pragma once

#include <cstddef>
#include <cstdio>
#include <cmath>

namespace BestMinimapInfo
{
    enum Fields
    {
        Scale = 1,
        Coordinates = 2,
        Heading = 4,
        Clock = 8
    };

    struct FieldRect
    {
        int left, top, width, height;
    };

    // Visible glyph+shadow bounds and the native line origin inside a TextBox.
    struct TextMetrics
    {
        FieldRect ink;
        int width, height, lineTop;
    };

    struct FlowLayout
    {
        FieldRect fields[4];
        int rows, height;
    };

    // Vanilla thin-panel corners occupy 9px at the top and 10px at the bottom;
    // Dark UI uses 7px. Keep the glyphs and their shadow clear of either skin.
    const int kMargin = 12;
    const int kVerticalTextGuard = 4;
    const int kVerticalMargin = kMargin + kVerticalTextGuard;

    inline int AvailableWidth(int panelWidth)
    {
        return panelWidth > 2 * kMargin ? panelWidth - 2 * kMargin : 1;
    }

    inline FlowLayout Flow(const TextMetrics* metrics, int count, int panelWidth)
    {
        FlowLayout layout = {};
        if (count <= 0)
            return layout;
        const int available = AvailableWidth(panelWidth);
        const int rowGap = 4;
        const int used = count < 4 ? count : 4;
        int top = kVerticalMargin;
        int viewportTop = 0;
        int viewportBottom = 0;
        for (int first = 0; first < used; )
        {
            int end = first;
            int rowWidth = 0;
            int inkTop = metrics[first].ink.top - metrics[first].lineTop;
            int inkBottom = inkTop;
            for (; end < used; ++end)
            {
                const TextMetrics& text = metrics[end];
                const int width = text.ink.width < 1 ? 1 : (text.ink.width > available ? available : text.ink.width);
                const int left = end == first ? 0 : rowWidth + 12;
                if (left + width > available)
                    break;
                FieldRect& rect = layout.fields[end];
                rect.left = left;
                rect.top = text.ink.top - text.lineTop;
                rect.width = width;
                rect.height = text.ink.height;
                rowWidth = left + width;
                if (rect.top < inkTop)
                    inkTop = rect.top;
                if (rect.top + rect.height > inkBottom)
                    inkBottom = rect.top + rect.height;
            }
            // Align the common font line across the row, then reserve the
            // combined ink bounds so ascenders and descenders stay visible.
            const int rowLeft = (panelWidth - rowWidth) / 2;
            const int lineTop = top - inkTop;
            for (int field = first; field < end; ++field)
            {
                layout.fields[field].left += rowLeft;
                layout.fields[field].top += lineTop;
                const int widgetTop = lineTop - metrics[field].lineTop;
                const int widgetBottom = widgetTop + metrics[field].height;
                if (widgetTop < viewportTop)
                    viewportTop = widgetTop;
                if (widgetBottom > viewportBottom)
                    viewportBottom = widgetBottom;
            }
            top += inkBottom - inkTop + rowGap;
            ++layout.rows;
            first = end;
        }
        const int nominalHeight = top - rowGap + kVerticalMargin;
        // A tall text region can extend past the measured ink margins. Keep
        // the complete padded viewport inside the footer and its ink centred.
        const int bottomOverhang = viewportBottom - nominalHeight;
        const int extra = -viewportTop > bottomOverhang ? -viewportTop : bottomOverhang;
        layout.height = nominalHeight + 2 * extra;
        if (extra > 0)
            for (int field = 0; field < used; ++field)
                layout.fields[field].top += extra;
        return layout;
    }

    struct Layout
    {
        int width;
        int height;
        int panelTop;
        int panelHeight;
    };

    inline Layout Plan(int panelHeight, int width, int height, int pad)
    {
        Layout layout = { width + 2 * pad, height + 2 * pad, 0, panelHeight };
        if (layout.panelHeight)
        {
            // The fixed corners of the vanilla thin panel need 98 pixels.
            if (layout.width < 100)
                layout.width = 100;
            // A game frame encloses both the map and its unskinned footer.
            // Start the footer at the image bottom, inside that shared frame.
            // Bare/circular maps retain their standalone thin footer skin.
            layout.panelTop = pad > 0 ? height + pad : height - 1;
            layout.height = layout.panelTop + layout.panelHeight;
        }
        return layout;
    }

    // Stable reference: the plugin's default Range=2000 is always 100%.
    // Display dimensions/aspect do not change the zoom setting.
    inline double ZoomPercent(double range)
    {
        if (!(range > 0 && range < 1e9))
            return 0;
        return 200000.0 / range;
    }

    inline void ZoomText(char* text, size_t capacity, double range)
    {
        const double percent = ZoomPercent(range);
        if (percent <= 0)
            sprintf_s(text, capacity, "--");
        else if (percent < 10)
            sprintf_s(text, capacity, "%.1f%%", percent);
        else
            sprintf_s(text, capacity, "%.0f%%", percent);
    }

    // Kenshi positions use ten native world units per physical metre.
    inline int CoordinateMetres(double native)
    {
        if (!(native > -1e9 && native < 1e9))
            return 0;
        const double metres = native / 10;
        return static_cast<int>(metres + (metres < 0 ? -0.5 : 0.5));
    }

    // Map image direction: zero is up/north, increasing clockwise.
    // Return -1 when the camera has no usable horizontal direction.
    inline int Bearing(double dx, double dy)
    {
        if (!(dx > -1e9 && dx < 1e9 && dy > -1e9 && dy < 1e9) || dx * dx + dy * dy < 1e-18)
            return -1;
        double degrees = std::atan2(dx, -dy) * 57.29577951308232;
        if (degrees < 0)
            degrees += 360;
        return static_cast<int>(degrees + 0.5) % 360;
    }

    inline bool Due(unsigned now, unsigned last, bool changed)
    {
        return changed || now - last >= 250;
    }

    inline bool WithinMap(int x, int y, int width, int height)
    {
        return x >= 0 && y >= 0 && x < width && y < height;
    }
}
