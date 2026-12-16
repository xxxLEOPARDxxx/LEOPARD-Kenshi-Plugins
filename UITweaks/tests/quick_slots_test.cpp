// Run from a writable test directory. Creates a fresh, isolated fixture.
#include "../QuickSlotData.h"
#ifdef NDEBUG
#error Test requires active assertions
#endif
#include <cassert>
#include <cstdio>
namespace Test
{
    struct World{void showPlayerAMessage(const char*,bool){}};World* ou=NULL;
    const char* Tr(const char* x){return x;}
    static int errors;
    void ErrorLog(const std::string&){++errors;}
    void DebugLog(const std::string&){}
    bool debug=false;
    bool OnMain(){return true;}
    std::string FullPath(const std::string& path){return path;}
    struct SaveManager
    {
        enum { SAVEGAME=1 };
        int signal;
        bool visible;
        std::string root,name;
        bool isVisible(){return visible;}
        std::string getSavePath(){return root;}
        void load(const std::string&){}
        void save(const std::string&,bool){}
    };
    namespace KenshiLib
    {
        enum { SUCCESS=1 };
        template<class T>int GetRealAddress(T){return 1;}
        template<class T>int AddHook(int,T,T*){return SUCCESS;}
    }
    #include "../QuickSlots.h"
    void save(SaveManager* m,const std::string& name,bool){m->name=name;m->signal=1;}
    void load(SaveManager* m,const std::string& name){m->name=name;}
    void write(const std::string& dir,int tick)
    {
        assert(CreateDirectoryA(dir.c_str(),NULL)||GetLastError()==ERROR_ALREADY_EXISTS);
        SavePreviewCodec::FileHandle file(CreateFileA((dir+"/quick.save").c_str(),GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL));
        assert(file.value!=INVALID_HANDLE_VALUE);
        DWORD wrote=0;
        assert(WriteFile(file.value,&tick,sizeof(tick),&wrote,NULL)&&wrote==sizeof(tick));
        ULARGE_INTEGER stamp;stamp.QuadPart=130000000000000000ULL+100000000ULL*tick;
        FILETIME when={stamp.LowPart,stamp.HighPart};
        assert(SetFileTime(file.value,NULL,NULL,&when));
    }
    void request(SaveManager& m,int index,int tick)
    {
        m.signal=0;QuickSlots::saveRequest(&m,"quicksave",false);
        assert(m.name==QuickSlotData::name(index));
        const std::string dir=m.root+"/"+m.name;
        QuickSlots::bind(dir,true);write(dir,tick);QuickSlots::finish(dir,true);
        assert(!QuickSlots::ticket.n);
        m.signal=0;QuickSlots::loadRequest(&m,"quicksave");assert(m.name==QuickSlotData::name(index));
    }
}
int main()
{
    using namespace Test;
    using namespace QuickSlotData;
    SaveManager m={};
    m.root="slot-test";
    assert(CreateDirectoryA(m.root.c_str(),NULL)); // never use an existing directory
    QuickSlots::nextSave=Test::save;QuickSlots::nextLoad=Test::load;QuickSlots::install();
    assert(limit(-1)==1&&limit(0)==1&&limit(100)==50);
    QuickSlots::count=1;QuickSlots::saveRequest(&m,"quicksave",false);assert(m.name=="quicksave");
    QuickSlots::count=3;m.signal=0;m.visible=true;
    QuickSlots::saveRequest(&m,"quicksave",false);assert(m.name=="quicksave");
    m.visible=false;m.signal=0;
    QuickSlots::saveRequest(&m,"autosave0",true);assert(m.name=="autosave0");
    m.signal=0;QuickSlots::saveRequest(&m,"Manual",false);assert(m.name=="Manual");
    write(path(m.root,0),1);
    request(m,1,2);request(m,2,3);request(m,3,4);request(m,1,5);
    assert(choose(m.root,3,true)==2);
    write(path(m.root,2),6); // manual overwrite is no longer managed
    assert(choose(m.root,3,true)==4&&choose(m.root,3,false)==1);
    QuickSlots::count=2;request(m,3,7);
    QuickSlots::count=2;assert(choose(m.root,2,false)==3&&choose(m.root,2,true)==1);
    write(path(m.root,0),8);assert(choose(m.root,2,false)==0);
    QuickSlots::count=50;
    m.signal=0;QuickSlots::saveRequest(&m,"quicksave",false);
    assert(m.name=="quicksave4");
    QuickSlots::bind(path(m.root,4),true);write(path(m.root,4),9);QuickSlots::finish(path(m.root,4),false);
    assert(choose(m.root,50,false)==0&&choose(m.root,50,true)==5);
    m.signal=0;QuickSlots::saveRequest(&m,"quicksave",false);
    QuickSlots::bind(path(m.root,6),true);assert(!QuickSlots::ticket.n);
    for(int i=5;i<=50;++i)request(m,i,i+10);
    assert(choose(m.root,50,true)==1&&choose(m.root,50,false)==50);
    m.signal=0;QuickSlots::saveRequest(&m,"quicksave",false);
    QuickSlots::bind(path(m.root,1),true);
    m.signal=0;QuickSlots::saveRequest(&m,"quicksave",false);
    assert(QuickSlots::ticket.accepted&&QuickSlots::ticket.n==1&&!m.signal);
    QuickSlots::finish(path(m.root,1),false);
    QuickSlots::saveRequest(&m,"quicksave",false);assert(QuickSlots::ticket.n==1);
    m.signal=0;QuickSlots::saveRequest(&m,"Manual",false);assert(!QuickSlots::ticket.n);
    request(m,1,60); // same timestamp as slot 50, later successful copy wins
    assert(!errors);
    for(int i=1;i<=MaxSlots;++i)write(path(m.root,i),100+i);
    assert(choose(m.root,50,true)==0);
    m.signal=0;QuickSlots::saveRequest(&m,"quicksave",false);assert(!m.signal&&errors==1);
    {
        FileHandle lock(CreateFileW(catalogPath(m.root).c_str(),GENERIC_READ,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL));
        assert(lock.value!=INVALID_HANDLE_VALUE);
        m.name="no load";
        QuickSlots::loadRequest(&m,"quicksave");
        assert(m.name=="no load"&&errors==2);
        QuickSlots::saveRequest(&m,"quicksave",false);
        assert(!m.signal&&errors==3);
    }
    {
        FileHandle truncated(CreateFileW(catalogPath(m.root).c_str(),GENERIC_WRITE,0,NULL,TRUNCATE_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL));
        assert(truncated.value!=INVALID_HANDLE_VALUE);
    }
    QuickSlots::loadRequest(&m,"quicksave");
    assert(m.name=="no load"&&errors==4);
    puts("PASS quickslots: original, rotation, manual conflicts, failed sync, quickload, shrink and 50-slot cap");
}
