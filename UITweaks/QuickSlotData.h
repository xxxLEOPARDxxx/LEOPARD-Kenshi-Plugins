#pragma once
#include "SavePreviewCodec.h"

// A number is reusable only when the game completed a quicksave to that
// exact slot and the main file still has the recorded revision. No renames,
// deletes or directory copies. A user-created slot is never adopted by name.
namespace QuickSlotData
{
    using SavePreviewCodec::Wide;
    using SavePreviewCodec::FileHandle;
    const int MaxSlots=50;
    inline int limit(int n){return n<1?1:n>MaxSlots?MaxSlots:n;}
    inline std::string name(int n)
    {
        if(!n)return "quicksave";
        char text[32];sprintf_s(text,"quicksave%d",n);return text;
    }
    inline std::string path(const std::string& root,int n){return root+"/"+name(n);}

    struct Revision
    {
        unsigned __int64 time,size;
        bool operator==(const Revision& other) const {return time==other.time&&size==other.size;}
    };
    struct Catalog
    {
        char magic[8];
        Revision entries[MaxSlots];
        unsigned __int64 order[MaxSlots];
        Catalog(){memcpy(magic,"UITQS001",8);memset(entries,0,sizeof(entries));memset(order,0,sizeof(order));}
        bool valid()const{return memcmp(magic,"UITQS001",8)==0;}
    };
    static_assert(sizeof(Catalog)==1208,"quicksave record size changed");
    inline std::wstring catalogPath(const std::string& root)
    {return Wide(root)+L"\\UITweaks-quicksaves.bin";}
    inline bool load(const std::string& root,Catalog& out)
    {
        if(root.empty())return false;
        out=Catalog();
        FileHandle file(CreateFileW(catalogPath(root).c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,
            OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,NULL));
        if(file.value==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
        DWORD got=0;
        return GetFileSize(file.value,NULL)==sizeof(out)&&ReadFile(file.value,&out,sizeof(out),&got,NULL)&&
            got==sizeof(out)&&out.valid();
    }
    inline bool store(const std::string& root,const Catalog& catalog)
    {
        const std::wstring target=catalogPath(root);
        wchar_t suffix[40];swprintf_s(suffix,L".%lu.tmp",GetCurrentProcessId());
        const std::wstring temp=target+suffix;
        bool ok=false;
        {
            FileHandle file(CreateFileW(temp.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL));
            if(file.value==INVALID_HANDLE_VALUE)return false;
            DWORD written=0;
            ok=WriteFile(file.value,&catalog,sizeof(catalog),&written,NULL)&&written==sizeof(catalog)&&FlushFileBuffers(file.value);
        }
        if(ok&&MoveFileExW(temp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
        DeleteFileW(temp.c_str());return false;
    }
    enum Status { Blocked, Free, Present };
    inline Status inspect(const std::string& slot,Revision& revision)
    {
        const std::wstring dir=Wide(slot);
        const DWORD flags=GetFileAttributesW(dir.c_str());
        if(flags==INVALID_FILE_ATTRIBUTES)return GetLastError()==ERROR_FILE_NOT_FOUND?Free:Blocked;
        if(!(flags&FILE_ATTRIBUTE_DIRECTORY)||(flags&FILE_ATTRIBUTE_REPARSE_POINT))return Blocked;
        WIN32_FILE_ATTRIBUTE_DATA data;
        if(!GetFileAttributesExW((dir+L"\\quick.save").c_str(),GetFileExInfoStandard,&data)||
           (data.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)))return Blocked;
        revision.time=(static_cast<unsigned __int64>(data.ftLastWriteTime.dwHighDateTime)<<32)|data.ftLastWriteTime.dwLowDateTime;
        revision.size=(static_cast<unsigned __int64>(data.nFileSizeHigh)<<32)|data.nFileSizeLow;
        return revision.time&&revision.size?Present:Blocked;
    }
    // Zero means leave the game's normal quicksave name alone. On shrinking
    // the pool keep higher slots intact and available for quickload.
    inline int choose(const std::string& root,int count,bool saving)
    {
        count=limit(count);
        if(count==1)return 0;
        Catalog catalog;
        if(!load(root,catalog))return -1; // Unreadable index, not an empty pool.
        int choice=0,managed=0;
        unsigned __int64 seq=0;
        Revision best={};
        if(!saving)inspect(path(root,0),best);
        for(int i=1;i<=MaxSlots&&(!saving||managed<count);++i)
        {
            const Revision& expected=catalog.entries[i-1];
            if(!saving&&!expected.time)continue;
            Revision found={};
            const Status state=inspect(path(root,i),found);
            if(saving&&state==Free)return i;
            if(state!=Present||!(found==expected))continue;
            ++managed;
            const unsigned __int64 order=catalog.order[i-1];
            if(!choice?(saving||found.time>=best.time):(saving?order<seq:order>seq))
            {seq=order;choice=i;}
        }
        return choice;
    }
    inline bool record(const std::string& root,int n)
    {
        Catalog catalog;
        if(n<1||n>MaxSlots||!load(root,catalog)||inspect(path(root,n),catalog.entries[n-1])!=Present)return false;
        catalog.order[n-1]=1+*std::max_element(catalog.order,catalog.order+MaxSlots);
        return store(root,catalog);
    }
}
