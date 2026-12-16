#include "../SaveBrowserData.h"
#include <cassert>
#include <cstdio>
using namespace SaveBrowserData;
int main(int argc,char** argv)
{
    volatile LONG stop=0;
    for(int n=1;n<argc;++n)
    {
        Meta m;
        assert(read(argv[n],m,stop));
        printf("%d %d %d %s %s\n",m.day,m.people,m.cats,m.clock.c_str(),m.version.c_str());
    }
    for(int w=960;w<=4096;w+=35)
    for(int h=620;h<=2160;h+=30)
    for(int setting=100;setting<=160;setting+=10)
    {
        for(int save=0;save<=1;++save)
        {
            Layout p(w,h,setting,save!=0);
            if(!p.usable())continue;
            assert(p.w<w&&p.h<h&&p.preview>0&&p.actions>p.preview+200);
            assert(p.top+p.count*p.row<=p.h-(save?68:20)&&p.col(7)<p.left);
            assert(p.col(7)==p.left-28&&p.actions-56-p.preview>=210);
            for(int k=0;k<7;++k)assert(p.col(k+1)-p.col(k)>=56);
        }
    }
    std::vector<Slot> slots(4);std::vector<size_t> visible;
    for(int k=0;k<4;++k)
    {
        Slot& s=slots[k];s.key=number(k);s.name=k==2 ? "autosave2" : "LEO";
        s.info.cats=k?12:120;s.info.valid=true;s.info.area=k?"B":"A";
        s.folder=k==3?"Home":"";s.time=100+k;s.index();
    }
    filter(slots,visible,"","",false,6,true);assert(visible.size()==4&&visible[0]==3);
    filter(slots,visible,"leo","",true,2,true);assert(visible.size()==3&&visible[0]==0);
    filter(slots,visible,"B","Home",false,0,true);assert(visible.size()==1&&visible[0]==3);
    filter(slots,visible,"autosave","",true,0,true);assert(visible.empty());
    for(int col=0;col<7;++col)for(int reverse=0;reverse<2;++reverse)
    {
        filter(slots,visible,"","",false,col,reverse!=0);
        assert(visible.size()==4&&std::set<size_t>(visible.begin(),visible.end()).size()==4);
        for(size_t j=1;j<visible.size();++j)
            assert(!Order(slots,col,reverse!=0)(visible[j],visible[j-1]));
    }
    Layout reference(2560,1440,120,false),high(2560,1440,160,false);
    assert(reference.h==1200&&high.h==1360&&high.row==46);
    assert(high.col(5)-high.col(4)>=88);
    assert(!Layout(800,600,120,false).usable());
    assert(Layout(1280,720,120,true).usable());
    Folders original,loaded;
    original.names.insert("A");original.names.insert("B");
    original.members["C:/saves/LEO"]="A";original.members["D:/saves/LEO"]="B";
    assert(loaded.decode(original.encode()));
    assert(original.names==loaded.names&&original.members==loaded.members);
    assert(!loaded.decode("Folder\tbad\tpath\n"));
    assert(!loaded.decode("Folder\ttruncated"));
    assert(loaded.decode("")&&loaded.names.empty()&&loaded.members.empty());
    Meta m;
    assert(!parse(tag("pfaction name")+tag("time day"),m)&&!m.valid);
    assert(money(2420384)=="c.2,420,384"&&money(-100)=="c.-100");
    puts("PASS: save browser");
}
