#pragma once
#include <string>

namespace BuildPreviewPolicy
{
    // Native order: reverse the unlocked group and sort by bulk cost, descending.
    struct Candidate
    {
        int index, cost;
        Candidate() : index(-1), cost(0) {}
        void consider(int i, int bulk, bool unlocked)
        {
            if (unlocked && (index < 0 || bulk >= cost))
            {
                index = i;
                cost = bulk;
            }
        }
    };

    inline bool refreshGroup(bool category, size_t index, size_t previous, size_t selected)
    {
        return category || index == previous || index == selected;
    }

    inline bool useBulk(size_t references, int bulk)
    {
        return references == 0 && bulk > 0;
    }

    // One chip per material. Move whole chips to the next line.
    struct Flow
    {
        int width, lines, next;
        explicit Flow(int w) : width(w), lines(1), next(0) {}
        int put(int pixels)
        {
            if (pixels > width) pixels = width;
            int x = next ? next + 8 : 0;
            if (x + pixels > width)
            {
                ++lines;
                x = 0;
            }
            next = x + pixels;
            return x;
        }
    };

    // The native renderer uses the record id as a PNG file name.
    inline bool safeIconId(const std::string& id)
    {
        return !id.empty() && id.size() < 220 &&
            id.find_first_of("\\/:*?\"<>|") == std::string::npos && id.find('\0') == std::string::npos;
    }
}
