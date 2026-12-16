#pragma once
#include "SavePreviewCodec.h"
#include <process.h>
#include <map>
#include <set>
#include <ctime>

namespace SaveBrowserData
{
    using SavePreviewCodec::Wide;
    using SavePreviewCodec::Utf8;
    using SavePreviewCodec::FileHandle;

    struct Layout
    {
        int w,h,side,left,top,body,row,count,preview,actions;
        Layout(int screenW,int screenH,int setting,bool save)
        {
            w=(std::min)(screenW-28,(std::max)(970,screenW*5/6));
            h=(std::min)(screenH-28,(std::max)(600,screenH*(setting+180)/360));
            side=(std::max)(266,w*24/100);
            left=w-side-48;
            top=124;
            body=h-top-(save ? 68 : 20);
            row=(std::min)(46,(std::max)(34,h/27));
            count=body/row;
            actions=h-214;
            preview=(std::min)((side-16)*9/16,actions-266);
        }
        bool usable() const { return left>=656 && h>=586 && count>=6 && preview>=80; }
        int col(int n) const
        {
            // Reserve enough room for numbers and short translated headings
            // before splitting the remaining space among the text columns.
            static const int base[]={0,105,193,291,359,415,488,596};
            static const int extra[]={0,42,59,72,76,80,91,100};
            const int spare=(std::max)(0,left-60-base[7]);
            return 32+base[n]+spare*extra[n]/100;
        }
    };

    inline std::string number(int value)
    {
        char buf[32];sprintf_s(buf,"%d",value);return buf;
    }
    inline std::string money(int value)
    {
        std::string s=number(value);
        for(int i=int(s.size())-3;i>(value<0 ? 1 : 0);i-=3)s.insert(i,",");
        return "c."+s;
    }
    inline std::string lower(const std::string& value)
    {
        std::wstring s=Wide(value);
        if(!s.empty())CharLowerBuffW(&s[0],DWORD(s.size()));
        return Utf8(s);
    }
    inline std::string clean(const std::string& value)
    {
        const size_t a=value.find_first_not_of(" \t\r\n");
        return a==std::string::npos ? "" : value.substr(a,value.find_last_not_of(" \t\r\n")-a+1);
    }
    struct Meta
    {
        std::string faction,area,version,clock;
        int cats,people,day;
        bool valid;
        Meta():cats(0),people(0),day(0),valid(false){}
    };
    struct Slot
    {
        std::string key,location,name,folder,date,query;
        __int64 time;
        Meta info;
        bool automatic;
        Slot():time(0),automatic(false){}
        void index()
        {
            query=lower(name+"\n"+info.faction+"\n"+info.area+"\n"+folder);
            automatic=lower(name).find("autosave")==0;
        }
    };

    struct Order
    {
        const std::vector<Slot>* data;
        int column;
        bool reverse;
        Order(const std::vector<Slot>& slots,int col,bool rev):data(&slots),column(col),reverse(rev){}
        static int cmp(__int64 a,__int64 b){return a<b ? -1 : a>b ? 1 : 0;}
        bool operator()(size_t x,size_t y) const
        {
            const Slot& a=(*data)[x];const Slot& b=(*data)[y];
            if(column!=0&&column!=6&&a.info.valid!=b.info.valid)return a.info.valid;
            int c=0;
            switch(column)
            {
            case 0:c=a.name.compare(b.name);break;
            case 1:c=a.info.faction.compare(b.info.faction);break;
            case 2:c=cmp(a.info.cats,b.info.cats);break;
            case 3:c=cmp(a.info.people,b.info.people);break;
            case 4:c=cmp(a.info.day,b.info.day);break;
            case 5:c=a.info.area.compare(b.info.area);break;
            default:c=cmp(a.time,b.time);break;
            }
            return c ? (reverse ? c>0 : c<0) : x<y;
        }
    };
    inline void filter(const std::vector<Slot>& slots,std::vector<size_t>& indices,const std::string& text,
                       const std::string& folder,bool hide,int col,bool desc)
    {
        indices.clear();
        const std::string needle=lower(clean(text));
        for(size_t i=0;i<slots.size();++i)
            if((!hide||!slots[i].automatic)&&(folder.empty()||slots[i].folder==folder)&&
               (needle.empty()||slots[i].query.find(needle)!=std::string::npos))indices.push_back(i);
        std::sort(indices.begin(),indices.end(),Order(slots,col,desc));
    }

    // Display-only metadata. Bounded lookups of length-prefixed fields around
    // Kenshi's player record. Never deserialize or write a game object here.
    inline std::string tag(const std::string& key)
    {
        const unsigned n=unsigned(key.size());return std::string(reinterpret_cast<const char*>(&n),4)+key;
    }
    inline bool field(const std::string& block,const char* key,int& out)
    {
        const std::string token=tag(key);
        size_t pos=block.find(token);
        if(pos==std::string::npos||block.size()-pos<token.size()+4)return false;
        memcpy(&out,block.data()+pos+token.size(),4);return true;
    }
    inline bool field(const std::string& block,const char* key,std::string& out)
    {
        int len;
        if(!field(block,key,len)||len<0||len>1024)return false;
        const std::string token=tag(key);
        const size_t pos=block.find(token)+token.size()+4;
        if(block.size()-pos<size_t(len))return false;
        out=block.substr(pos,len);
        return out.find('\0')==std::string::npos && Utf8(Wide(out))==out;
    }
    inline bool parse(const std::string& buffer,Meta& out)
    {
        const size_t at=buffer.rfind(tag("pfaction name"));
        if(at==std::string::npos)return false;
        const size_t from=at>65536 ? at-65536 : 0;
        const std::string record=buffer.substr(from,at-from+16384);
        const size_t day=record.rfind(tag("time day"),at-from);
        if(day==std::string::npos)return false;
        const std::string body=record.substr(day>8192 ? day-8192 : 0);
        const std::string values=record.substr(day);
        Meta m;
        if(!field(values,"pfaction name",m.faction)||!field(values,"version",m.version)||m.version.empty()||
           !field(values,"player money",m.cats)||!field(values,"members",m.people)||
           !field(values,"time day",m.day)||m.people<0||m.day<0)return false;
        field(values,"area",m.area);
        int h=0,min=0;
        if(field(body,"time hour",h)&&field(body,"time minute",min)&&h>=0&&h<24&&min>=0&&min<60)
        {char buf[20];sprintf_s(buf,"%02d:%02d",h,min);m.clock=buf;}
        m.valid=true;out=m;return true;
    }

    inline bool read(const std::string& key,Meta& meta,volatile LONG& stop)
    {
        FileHandle file(CreateFileW((Wide(key)+L"\\quick.save").c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                                    NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL));
        LARGE_INTEGER size;
        if(file.value==INVALID_HANDLE_VALUE||!GetFileSizeEx(file.value,&size))return false;
        const int chunk=512*1024;
        std::string bytes;
        for(__int64 end=size.QuadPart;end>0 && size.QuadPart-end<64*1024*1024 && !stop;end-=chunk)
        {
            LARGE_INTEGER off;
            off.QuadPart=(std::max)(__int64(0),end-chunk-65536);
            const DWORD n=DWORD((std::min)(size.QuadPart,end+16384)-off.QuadPart);
            bytes.resize(n);
            DWORD got=0;
            if(!SetFilePointerEx(file.value,off,NULL,FILE_BEGIN)||!ReadFile(file.value,&bytes[0],n,&got,NULL)||got!=n)return false;
            if(parse(bytes,meta))return true;
        }
        return false;
    }

    // The worker has no pointers into MyGUI, Kenshi or the current browser.
    // One bounded batch in flight. A stale batch is discarded by generation.
    struct Request
    {
        size_t index;
        std::string key;
        Meta info;
        Request(size_t i,const std::string& k):index(i),key(k){}
    };
    // Owned by the sole reader while a batch is running. Never retain the
    // file buffer or a game object. Keep at most 128 successfully parsed slots.
    struct MetadataCache
    {
        struct Item
        {
            SavePreviewCodec::Header revision;
            Meta info;
            unsigned __int64 age;
        };
        typedef std::map<std::string,Item> Items;
        Items items;
        unsigned __int64 clock;
        MetadataCache():clock(0){}
        bool fetch(const std::string& key,Meta& out,volatile LONG& stop)
        {
            SavePreviewCodec::Header before={},after={};
            if(stop||!SavePreviewCodec::Stamp(key,before))return false;
            Items::iterator it=items.find(key);
            if(it!=items.end()&&SavePreviewCodec::SameRevision(it->second.revision,before))
            {
                it->second.age=++clock;
                out=it->second.info;
                return true;
            }
            Meta info;
            if(!read(key,info,stop)||stop||!SavePreviewCodec::Stamp(key,after)||
               !SavePreviewCodec::SameRevision(before,after))return false;
            if(it==items.end()&&items.size()>=128)
            {
                Items::iterator oldest=items.begin();
                for(Items::iterator i=items.begin();i!=items.end();++i)
                    if(i->second.age<oldest->second.age)oldest=i;
                items.erase(oldest);
            }
            Item item={after,info,++clock};
            if(it!=items.end())items.erase(it);
            items.insert(std::make_pair(key,item));
            out=info;
            return true;
        }
    };
    struct Reader
    {
        unsigned generation;
        volatile LONG stop;
        HANDLE thread;
        std::vector<Request> work;
        MetadataCache& cache;
        Reader(unsigned id,MetadataCache& storage):generation(id),stop(0),thread(NULL),cache(storage){}
        static unsigned __stdcall run(void* arg)
        {
            Reader& r=*static_cast<Reader*>(arg);
            try
            {
                for(size_t i=0;i<r.work.size()&&!r.stop;++i)
                    r.cache.fetch(r.work[i].key,r.work[i].info,r.stop);
                return 0;
            }
            catch(...){return 1;}
        }
    };

    // Virtual folders: a private UTF-8 catalogue, never a path for a file operation.
    struct Folders
    {
        std::set<std::string> names;
        std::map<std::string,std::string> members;
        static std::wstring path()
        {
            wchar_t base[MAX_PATH];
            DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,MAX_PATH);
            if(!n||n>=MAX_PATH)return L"";
            return std::wstring(base)+L"\\kenshi\\UITweaks-save-folders.txt";
        }
        bool load()
        {
            names.clear();members.clear();
            const std::wstring p=path();
            if(p.empty())return false;
            FileHandle file(CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL));
            if(file.value==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
            DWORD length=GetFileSize(file.value,NULL);
            if(length>4*1024*1024)return false;
            std::string data(length,'\0');DWORD readCount=0;
            if(length&&(!ReadFile(file.value,&data[0],length,&readCount,NULL)||readCount!=length))return false;
            return decode(data);
        }
        bool decode(const std::string& data)
        {
            names.clear();members.clear();
            if(data.find('\0')!=std::string::npos||data.find('\r')!=std::string::npos||Utf8(Wide(data))!=data)return false;
            for(size_t start=0;start<data.size();)
            {
                const size_t end=data.find('\n',start);
                if(end==std::string::npos)return false;
                const std::string line=data.substr(start,end-start);
                const size_t tab=line.find('\t');
                if(tab==std::string::npos||!tab||line.find('\t',tab+1)!=std::string::npos)return false;
                const std::string name=line.substr(0,tab);
                names.insert(name);
                if(tab+1<line.size())members[line.substr(tab+1)]=name;
                start=end+1;
            }
            return true;
        }
        std::string encode() const
        {
            std::string data;
            for(auto i=names.begin();i!=names.end();++i)data+=*i+"\t\n";
            for(auto i=members.begin();i!=members.end();++i)data+=i->second+"\t"+i->first+"\n";
            return data;
        }
        bool write() const
        {
            const std::wstring p=path();
            if(p.empty())return false;
            const std::string data=encode();
            if(data.size()>4*1024*1024)return false;
            const std::wstring tmp=p+L"."+Wide(number(GetCurrentProcessId()))+L".tmp";
            bool written=false;
            {
                FileHandle file(CreateFileW(tmp.c_str(),GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL));
                if(file.value==INVALID_HANDLE_VALUE)return false;
                DWORD wrote=0;
                written=WriteFile(file.value,data.data(),DWORD(data.size()),&wrote,NULL)&&wrote==data.size()&&FlushFileBuffers(file.value);
            }
            if(written&&MoveFileExW(tmp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
            DeleteFileW(tmp.c_str()); // only the temporary catalog created by this call
            return false;
        }
    };
}
