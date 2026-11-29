#include <cstdio>
#include "../MinimapInfoPolicy.h"

int main()
{
    int checks = 0;
    int failures = 0;
#define C(condition) do { ++checks; if (!(condition)) { ++failures; std::printf("FAIL line %d: %s\n", __LINE__, #condition); } } while (0)
    const BestMinimapInfo::TextMetrics metrics[4] = {
        { {0, 4, 120, 20}, 120, 28, 2 }, { {0, 4, 100, 20}, 100, 28, 2 },
        { {0, 4, 210, 20}, 210, 28, 2 }, { {0, 4, 88, 20}, 88, 28, 2 }
    };
    BestMinimapInfo::FlowLayout layout = BestMinimapInfo::Flow(metrics, 4, 420);
    C(layout.rows == 2);
    C(layout.height == 76);
    C(layout.fields[0].left == 94 && layout.fields[1].left == 226);
    C(layout.fields[2].left == 55 && layout.fields[3].left == 277);
    C(layout.fields[2].top == 40);
    layout = BestMinimapInfo::Flow(metrics, 1, 420);
    C(layout.rows == 1 && layout.height == 52 && layout.fields[0].left == 150);
    layout = BestMinimapInfo::Flow(metrics, 0, 420);
    C(layout.rows == 0 && layout.height == 0);
    for (int width = 80; width <= 420; width += 10)
    {
        for (int count = 1; count <= 4; ++count)
        {
            layout = BestMinimapInfo::Flow(metrics, count, width);
            C(layout.rows >= 1 && layout.rows <= count);
            for (int first = 0; first < count; )
            {
                int end = first;
                while (end + 1 < count && layout.fields[end + 1].top == layout.fields[first].top)
                    ++end;
                const int right = width - layout.fields[end].left - layout.fields[end].width;
                C(layout.fields[first].left >= right && layout.fields[first].left - right <= 1 ||
                  right >= layout.fields[first].left && right - layout.fields[first].left <= 1);
                first = end + 1;
            }
            for (int field = 0; field < count; ++field)
            {
                const BestMinimapInfo::FieldRect& rect = layout.fields[field];
                C(rect.width > 0 && rect.height == 20);
                C(rect.left >= 12 && rect.left + rect.width <= width - 12);
                C(rect.top >= 12 && rect.top + rect.height <= layout.height - 12);
                if (field && layout.fields[field - 1].top == rect.top)
                    C(layout.fields[field - 1].left + layout.fields[field - 1].width + 12 <= rect.left);
            }
        }
    }
    // Each wrapped row can contain two captions with different ink bounds.
    const BestMinimapInfo::TextMetrics mixed[4] = {
        { {0, 3, 55, 14}, 55, 25, 5 }, { {0, 9, 65, 16}, 65, 27, 6 },
        { {0, 14, 65, 20}, 65, 39, 3 }, { {0, 1, 60, 25}, 60, 30, 3 }
    };
    layout = BestMinimapInfo::Flow(mixed, 4, 170);
    C(layout.rows == 2 && layout.height == 90);
    C(layout.fields[0].top == 16 && layout.fields[1].top == 21);
    C(layout.fields[3].top == 41 && layout.fields[2].top == 54);
    C(layout.fields[0].left == 19 && layout.fields[1].left == 86);
    C(layout.fields[2].left == 16 && layout.fields[3].left == 93);
    const BestMinimapInfo::TextMetrics tall = {{0, 28, 50, 10}, 50, 90, 25};
    layout = BestMinimapInfo::Flow(&tall, 1, 100);
    C(layout.fields[0].top == 52 && layout.height == 114);
    std::printf("%d info flow/overflow checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
