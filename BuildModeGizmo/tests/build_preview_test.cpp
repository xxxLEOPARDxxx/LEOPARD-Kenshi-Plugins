#include <cassert>
#include "../BuildPreviewPolicy.h"
using namespace BuildPreviewPolicy;
int main() {
    int all=0, changed=0, variant=0, cleared=0;
    for (size_t i=0; i<10000; ++i)
    {
        all += refreshGroup(true,i,1,3);
        changed += refreshGroup(false,i,1,3);
        variant += refreshGroup(false,i,3,3);
        cleared += refreshGroup(false,i,3,size_t(-1));
    }
    assert(all==10000 && changed==2 && variant==1 && cleared==1);
    Candidate best;
    assert(best.index == -1);
    best.consider(0, 5, true);
    best.consider(1, 200, false);
    best.consider(2, 4, true);
    assert(best.index == 0);
    best.consider(3, 5, true);
    assert(best.index == 3);
    best.consider(4, 6, true);
    assert(best.index == 4);
    assert(!useBulk(1, 12) && useBulk(0, 5) && !useBulk(0, 0) && !useBulk(0, -1));
    for (int w=110;w<=1000;++w) {
        Flow flow(w);
        assert(flow.lines==1);
        for (int i=0;i<32;++i) {
            const int before=flow.lines;
            int x=flow.put((i*37)%360+1);
            assert(x>=0 && flow.next<=w && x<flow.next);
            assert(before==flow.lines || (before+1==flow.lines && x==0));
        }
    }
    Flow small(158);
    assert(small.put(80)==0 && small.put(70)==88 && small.lines==1);
    assert(small.put(200)==0 && small.next==158 && small.lines==2);
    assert(safeIconId("123-A mod.mod"));
    assert(!safeIconId("") && !safeIconId("../temp") && !safeIconId("C:x") && !safeIconId("a\\b"));
    return 0;
}
