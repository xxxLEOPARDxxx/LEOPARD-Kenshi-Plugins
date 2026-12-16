#pragma once
#include <algorithm>
#include <cstddef>
#include <vector>

// Indices always refer to the current source snapshot, including after filtering.
// Build once per filter change. Resolve relatives only on selection/hover changes.
namespace ResearchGraph
{
    struct Node
    {
        int level;
        int category;
        std::vector<int> parents;
    };

    struct Position { int col, row; };

    struct Layout
    {
        std::vector<Position> pos;
        int cols, rows;
    };

    namespace Detail
    {
        inline bool valid(int i, std::size_t count)
        {
            return i >= 0 && static_cast<std::size_t>(i) < count;
        }

        // Depth within a level only. Modded levels may be sparse, reversed,
        // or repeated. Never use a level number as an array size or index.
        struct Visit
        {
            int id, depth;
            std::size_t next;
            explicit Visit(int i) : id(i), depth(0), next(0) {}
        };

        struct Entry
        {
            int id, level, depth, category;
            double key;
            Entry(int i, const Node& n, int d)
                : id(i), level(n.level), depth(d), category(n.category), key(0) {}
        };

        inline bool byColumn(const Entry& a, const Entry& b)
        {
            return a.level != b.level ? a.level < b.level : a.depth < b.depth;
        }

        inline bool byRow(const Entry& a, const Entry& b)
        {
            if (a.category != b.category) return a.category < b.category;
            return a.key != b.key ? a.key < b.key : a.id < b.id;
        }
    }

    inline Layout arrange(const std::vector<Node>& nodes, const std::vector<bool>& visible)
    {
        using namespace Detail;
        Layout result;
        result.cols = result.rows = 0;
        const Position hidden = { -1, -1 };
        result.pos.assign(nodes.size(), hidden);
        enum { Hidden = -3, Active = -2, Unseen = -1 };
        std::vector<int> depth(nodes.size(), Hidden);
        std::vector<Entry> order;
        for (std::size_t i = 0; i < nodes.size() && i < visible.size(); ++i)
            if (visible[i]) depth[i] = Unseen;

        // Explicit DFS stack keeps deep chains off the game's call stack.
        // Ignore only a cycle's back edge; outgoing branches still get depths.
        std::vector<Visit> stack;
        for (std::size_t i = 0; i < nodes.size(); ++i)
        {
            if (depth[i] != Unseen) continue;
            stack.push_back(Visit(static_cast<int>(i)));
            depth[i] = Active;
            while (!stack.empty())
            {
                Visit& v = stack.back();
                const Node& n = nodes[v.id];
                if (v.next == n.parents.size())
                {
                    depth[v.id] = v.depth;
                    order.push_back(Entry(v.id, n, v.depth));
                    stack.pop_back();
                    continue;
                }
                int p = n.parents[v.next];
                if (valid(p, nodes.size()) && n.level == nodes[p].level)
                {
                    if (depth[p] == Unseen)
                    {
                        depth[p] = Active;
                        stack.push_back(Visit(p));
                        continue; // re-examine p when its depth is known
                    }
                    if (depth[p] >= v.depth) v.depth = depth[p] + 1;
                }
                ++v.next;
            }
        }

        // Keep categories contiguous and align each branch with the mean row
        // of its visible prerequisites. The source order breaks equal scores.
        std::sort(order.begin(), order.end(), byColumn);
        for (std::size_t start = 0; start < order.size(); )
        {
            std::size_t end = start;
            while (end < order.size() && order[start].level == order[end].level
                   && order[start].depth == order[end].depth)
            {
                Entry& item = order[end++];
                const std::vector<int>& parents = nodes[item.id].parents;
                double sum = 0;
                int count = 0;
                for (std::size_t j = 0; j < parents.size(); ++j)
                {
                    int p = parents[j];
                    if (!valid(p, nodes.size()) || result.pos[p].row < 0) continue;
                    sum += result.pos[p].row;
                    ++count;
                }
                item.key = count ? sum / count : static_cast<double>(nodes.size());
            }
            std::sort(order.begin() + start, order.begin() + end, byRow);
            int row = 0;
            for (; start < end; ++start)
            {
                Position& pos = result.pos[order[start].id];
                pos.col = result.cols;
                pos.row = row++;
            }
            if (row > result.rows) result.rows = row;
            ++result.cols;
        }
        return result;
    }

    // Build the reverse links once per snapshot. Reuse traversal storage on hover.
    struct Relations
    {
        std::vector<std::size_t> offset;
        std::vector<int> children, pending, seen;
        void build(const std::vector<Node>& nodes)
        {
            offset.assign(nodes.size()+1, 0);
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                const std::vector<int>& parents = nodes[i].parents;
                for (std::size_t j = 0; j < parents.size(); ++j)
                    if (Detail::valid(parents[j], nodes.size()))
                        ++offset[parents[j]];
            }
            for (std::size_t i = 1; i < offset.size(); ++i)
                offset[i] += offset[i-1];
            children.resize(offset.back());
            for (std::size_t i = 0; i < nodes.size(); ++i)
            {
                const std::vector<int>& parents = nodes[i].parents;
                for (std::size_t j = 0; j < parents.size(); ++j)
                    if (Detail::valid(parents[j], nodes.size()))
                        children[--offset[parents[j]]] = static_cast<int>(i);
            }
        }

        void mark(const std::vector<Node>& nodes, int selected, std::vector<int>& result)
        {
            result.assign(nodes.size(), 0);
            if (!Detail::valid(selected, nodes.size()) || offset.size()!=nodes.size()+1) return;
            pending.clear();
            pending.reserve(nodes.size());
            seen.assign(nodes.size(), 0);
            for (int direction = 1; direction >= -1; direction -= 2)
            {
                pending.push_back(selected);
                seen[selected] = direction;
                while (!pending.empty())
                {
                    int i = pending.back();
                    pending.pop_back();
                    const std::vector<int>& links = direction > 0 ? children : nodes[i].parents;
                    std::size_t begin = direction > 0 ? offset[i] : 0;
                    std::size_t end = direction > 0 ? offset[i+1] : links.size();
                    for (std::size_t j = begin; j < end; ++j)
                    {
                        int next = links[j];
                        if (!Detail::valid(next, nodes.size()) || seen[next] == direction) continue;
                        result[next] = seen[next] = direction;
                        pending.push_back(next);
                    }
                }
            }
        }
    };

    inline std::vector<int> relatives(const std::vector<Node>& nodes, int selected)
    {
        Relations links;
        links.build(nodes);
        std::vector<int> result;
        links.mark(nodes,selected,result);
        return result;
    }
}
