// Standalone VC10 console test, run with assertions enabled.
#include "../ResearchGraph.h"
#include <cassert>
#include <climits>
#include <cstdio>
#include <set>
#include <utility>

using namespace ResearchGraph;

static void check(const Layout& l, const std::vector<bool>& visible)
{
    std::set<std::pair<int,int> > occupied;
    int width = 0, height = 0;
    for (size_t i = 0; i < l.pos.size(); ++i)
    {
        const Position& p = l.pos[i];
        if (i >= visible.size() || !visible[i])
        {
            assert(p.col == -1 && p.row == -1);
            continue;
        }
        assert(p.col >= 0 && p.row >= 0);
        assert(occupied.insert(std::make_pair(p.col,p.row)).second);
        if (p.col >= width) width = p.col+1;
        if (p.row >= height) height = p.row+1;
    }
    assert(width == l.cols && height == l.rows);
}

int main()
{
    std::vector<Node> nodes;
    std::vector<bool> mask;
    check(arrange(nodes,mask),mask);
    nodes.resize(7);
    mask.resize(nodes.size(),true);
    for (int i = 0; i < 7; ++i)
    {
        nodes[i].level = i < 3 ? 1 : (i < 6 ? 4 : INT_MAX);
        nodes[i].category = 0;
    }
    nodes[0].category = 1;
    nodes[3].parents.push_back(2);
    nodes[4].parents.push_back(1);
    nodes[4].parents.push_back(-1);
    nodes[4].parents.push_back(INT_MAX);
    nodes[4].parents.push_back(4);
    nodes[5].parents.push_back(4);
    nodes[5].parents.push_back(4);
    nodes[5].parents.push_back(3);
    nodes[6].parents.push_back(5);
    Layout l = arrange(nodes,mask);
    assert(l.pos.size() == nodes.size());
    check(l,mask);
    assert(l.cols == 4 && l.rows == 3);
    assert(l.pos[0].row == 2 && l.pos[1].row == 0);
    assert(l.pos[4].row < l.pos[3].row); // do not cross independent chains
    assert(l.pos[3].col == 1 && l.pos[5].col == 2 && l.pos[6].col == 3);
    std::vector<int> r = relatives(nodes,4);
    assert(r.size() == nodes.size() && r[4] == 0 && r[1] == -1);
    assert(r[0] == 0 && r[2] == 0 && r[3] == 0 && r[5] == 1 && r[6] == 1);
    r = relatives(nodes,6);
    assert(r[1] == -1 && r[2] == -1 && r[5] == -1 && r[0] == 0);
    assert(relatives(nodes,-1) == std::vector<int>(nodes.size(),0));
    assert(relatives(nodes,7) == std::vector<int>(nodes.size(),0));

    Relations links;
    links.build(nodes);
    links.mark(nodes,0,r);
    const size_t capacity=links.pending.capacity();
    for(int k=0;k<1000;++k)
    {
        const int focus=k%9-1;
        links.mark(nodes,focus,r);
        assert(r==relatives(nodes,focus)&&links.pending.capacity()==capacity);
    }
    mask[3] = mask[4] = false;
    l = arrange(nodes,mask);
    check(l,mask);
    assert(l.cols == 3 && l.pos[5].col == 1);
    mask.resize(2);
    l = arrange(nodes,mask);
    check(l,mask);
    assert(l.cols == 1 && l.rows == 2);
    mask.assign(nodes.size(),false);
    check(arrange(nodes,mask),mask);

    // Long same-tier modded chain, back edge in its middle and disconnected cycle.
    const int n = 30000;
    nodes.assign(n,Node());
    mask.assign(n,true);
    for (int i = 0; i < n-3; ++i) nodes[i].parents.push_back(i+1);
    nodes[9000].parents.push_back(8000);
    nodes[n-1].parents.push_back(n-2);
    nodes[n-2].parents.push_back(n-1);
    l = arrange(nodes,mask);
    check(l,mask);
    assert(l.cols == n-2 && l.rows == 2);
    assert(l.pos[0].col == n-3 && l.pos[n-3].col == 0);
    links.build(nodes);
    links.mark(nodes,8500,r);
    assert(r[8500] == 0 && r[0] == 1 && r[n-3] == -1 && r[n-1] == 0);
    std::puts("Research graph tests passed");
    return 0;
}
