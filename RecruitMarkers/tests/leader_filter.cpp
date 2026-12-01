#include <cstdio>
#include <vector>
#include <algorithm>
namespace Ogre { struct Vector3 {float x,y;Vector3(float a=0,float b=0):x(a),y(b){} float squaredDistance(const Vector3& b)const{return (x-b.x)*(x-b.x)+(y-b.y)*(y-b.y);} }; }
namespace MyGUI { struct IntSize {int width,height;IntSize(int w,int h):width(w),height(h){} }; }
struct UtilityT {};
struct hand {unsigned int index,serial;};
typedef unsigned long DWORD;
const int kDefaultMarkerLimit=32;
float g_headGap=.4f;
int g_iconSize=40,g_leaderSize=20;
bool SafeProject(UtilityT*, const Ogre::Vector3& p, float& x, float& y){x=p.x;y=p.y;return true;}
enum {CHARACTER=1,BUILDING=2};
struct ActivePlatoon;
struct RootObject {int type;RootObject():type(CHARACTER){} virtual ~RootObject(){} int getDataType(){return type;} };
struct Character:RootObject {
 bool dead,player,animal,unique,trader;int platoonReads,deadReads;ActivePlatoon* platoon;Ogre::Vector3 pos;
 Character():dead(false),player(false),animal(false),unique(false),trader(false),platoonReads(0),deadReads(0),platoon(0){}
 Ogre::Vector3 getPosition(){return pos;}bool isDead(){++deadReads;return dead;}bool isPlayerCharacter(){return player;}
 void* isAnimal(){return animal?this:0;}ActivePlatoon* getPlatoon(){++platoonReads;return platoon;}
};
struct Roster {std::vector<RootObject*> data;int forcedSize,reads;Roster():forcedSize(-1),reads(0){}
 int size()const{return forcedSize<0?(int)data.size():forcedSize;}RootObject* operator[](int i){++reads;return data[i];}};
struct ActivePlatoon {Character* squadleader;Roster things;ActivePlatoon():squadleader(0){} };
bool g_showLeaders=true,g_playerLeaders=true,g_showAnimals=true,g_showUnique=false,g_showGeneric=false,g_showTraders=true;
const char* g_traderKey="is trader";
bool TemplateUnique(Character*c){return c->unique;}bool TemplateFlag(Character*c,const char*){return c->trader;}
#define EXCEPTION_EXECUTE_HANDLER 1
#include "leader_filter_under_test.h"
int checks=0,failures=0;
void check(bool ok,const char* name){++checks;if(!ok){++failures;std::printf("FAIL %s\n",name);}}
bool leader(Character& c){bool u=false,r=false,t=false,l=false;float d=0;Ogre::Vector3 p;SafeFilter(&c,Ogre::Vector3(),u,r,t,l,d,p);return l;}
void join(ActivePlatoon&p,Character&c){c.platoon=&p;p.things.data.push_back(&c);}

Marker marker(unsigned int id,float distance,bool visible,bool recruit,bool trader,bool leader)
{
    Marker result={};
    result.who.index=id;
    result.who.serial=1;
    result.distance=distance;
    result.inView=visible;
    result.recruit=recruit;
    result.trader=trader;
    result.leader=leader;
    return result;
}

void keepMarker(std::vector<Marker>& recruits,std::vector<Marker>& traders,
                std::vector<Marker>& leaders,const Marker& m,size_t limit)
{
    KeepMarkers(recruits,traders,leaders,m,limit,m.inView ? RecruitRole|TraderRole|LeaderRole : 0);
}

void selection()
{
    std::vector<Marker> recruits,traders,leaders,result;
    for (unsigned int i=0;i<256;++i)
        keepMarker(recruits,traders,leaders,marker(i,static_cast<float>(i),true,false,false,true),128);
    keepMarker(recruits,traders,leaders,marker(256,400,true,true,true,true),128);
    MergeMarkers(result,recruits,traders,leaders);
    check(result.size()==129&&leaders.size()==128,"128 nearby leaders do not evict recruits or traders");
    check(result.back().recruit&&result.back().trader&&!result.back().leader,"a dual-role actor keeps both slots without a lost star reserving screen space");

    recruits.clear();traders.clear();leaders.clear();
    keepMarker(recruits,traders,leaders,marker(1,1,false,true,false,false),1);
    keepMarker(recruits,traders,leaders,marker(2,12,true,true,true,true),1);
    keepMarker(recruits,traders,leaders,marker(3,14,true,true,true,true),1);
    MergeMarkers(result,recruits,traders,leaders);
    check(result.size()==1&&result[0].who.index==2,"an on-screen target wins against closer off-screen targets");
    check(result[0].recruit&&result[0].trader&&result[0].leader,"one target with three eligible roles is merged");
    check(!CanImprove(recruits,marker(3,14,true,true,false,false),1),"filled visible heap skips needless projection of farther characters");
    check(CanImprove(recruits,marker(4,4,false,true,false,false),1),"closer candidate is still eligible for projection");

    recruits.clear();traders.clear();leaders.clear();
    for(unsigned int i=0;i<160;++i){
        keepMarker(recruits,traders,leaders,marker(i*3,static_cast<float>(i),true,true,false,false),128);
        keepMarker(recruits,traders,leaders,marker(i*3+1,static_cast<float>(i),true,false,true,false),128);
        keepMarker(recruits,traders,leaders,marker(i*3+2,static_cast<float>(i),true,false,false,true),128);
    }
    MergeMarkers(result,recruits,traders,leaders);
    check(result.size()==384&&result.back().who.index==383,"full capacity has exactly 128 nearest targets of each role");
    check(g_maxMarkers==32,"32 markers per type is the factory default");

    std::vector<Marker> pending;
    Marker checked=marker(1,1,true,false,false,false);checked.checked=true;
    KeepCandidate(pending,checked,1,ByScanPriority);
    KeepCandidate(pending,marker(2,5,true,false,false,false),1,ByScanPriority);
    KeepCandidate(pending,marker(3,0,false,false,false,false),1,ByScanPriority);
    check(pending.size()==1&&pending[0].who.index==2,"an untested visible recruit gets a scan before an expired or off-screen entry");
    Marker expired=marker(4,9,true,true,false,false);expired.checked=true;expired.checkAge=12000;
    KeepCandidate(pending,expired,1,ByScanPriority);
    check(pending[0].who.index==4,"a displayed recruit cannot miss rechecks indefinitely");
    expired.who.index=5;expired.distance=20;expired.checkAge=13000;
    KeepCandidate(pending,expired,1,ByScanPriority);
    check(pending[0].who.index==5,"oldest displayed recruit is rechecked first");
    UtilityT utility;
    check(NearScreen(&utility,MyGUI::IntSize(1920,1080),Ogre::Vector3(10,900)),"visible target accepted by approximate projection");
    check(!NearScreen(&utility,MyGUI::IntSize(1920,1080),Ogre::Vector3(-100,900)),"off-screen target has lower priority");
    const MyGUI::IntSize view(1920,1080);
    MarkerLayout layout;
    Marker edge=marker(6,5,true,false,true,false);
    check(!LayoutMarker(edge,view,-25,100,layout),"projection near the display margin is not enough for a visible coin");
    check(LayoutMarker(edge,view,-19,100,layout),"a partially visible coin belongs in the selection");
    edge.recruit=true;edge.leader=true;
    check(LayoutMarker(edge,view,960,600,layout)&&layout.coinLeft-layout.recruitLeft==44&&layout.starLeft-layout.coinLeft==44,
          "three selected roles fit next to one another");
    check(LayoutMarker(edge,view,-30,100,layout)&&RolesInView(edge,view,-30,100)==0,
          "a single surviving role cannot borrow visibility from a wider group");
    check(RolesInView(edge,view,-15,100)==(RecruitRole|TraderRole),"screen-edge score reflects the width of each role");
}
int main(){
 Character merchant;merchant.trader=true;
 bool u=false,r=false,t=false,l=false;float d=0;Ogre::Vector3 pos;
 merchant.pos=Ogre::Vector3(1500.f);
 check(SafeFilter(&merchant,Ogre::Vector3(),u,r,t,l,d,pos)&&t,"150 m includes a trader at 1500 world units");
 merchant.pos=Ogre::Vector3(1501.f);
 check(!SafeFilter(&merchant,Ogre::Vector3(),u,r,t,l,d,pos),"150 m excludes a trader beyond 1500 world units");
 g_maxDistanceSquared=MarkerRangeSquared(20);merchant.pos=Ogre::Vector3(200.f);
 check(SafeFilter(&merchant,Ogre::Vector3(),u,r,t,l,d,pos),"minimum distance is 200 world units");
 g_maxDistanceSquared=MarkerRangeSquared(5000);merchant.pos=Ogre::Vector3(50000.f);
 check(SafeFilter(&merchant,Ogre::Vector3(),u,r,t,l,d,pos),"maximum distance includes 50000 world units");
 merchant.pos=Ogre::Vector3(50001.f);
 check(!SafeFilter(&merchant,Ogre::Vector3(),u,r,t,l,d,pos),"maximum distance excludes beyond 50000 world units");
 g_maxDistanceSquared=MarkerRangeSquared(150);
 selection();
 ActivePlatoon p;Character c,other;join(p,c);p.squadleader=&c;
 check(!leader(c),"singleton is not a meaningful squad leader");
 c.trader=true;check(!leader(c),"solo merchant retains coin eligibility without star");c.trader=false;
 g_showGeneric=true;check(!leader(c),"solo recruit eligibility cannot turn into a leader star");g_showGeneric=false;
 join(p,other);check(leader(c),"real leader with one living follower is shown");
 check(!leader(other),"ordinary member is not a leader");
 other.dead=true;check(!leader(c),"dead follower does not turn singleton into useful squad");other.dead=false;
 ActivePlatoon foreign;other.platoon=&foreign;check(!leader(c),"stale member from another squad does not count");other.platoon=&p;
 p.things.data[1]=&c;check(!leader(c),"duplicate self pointer is not another person");p.things.data[1]=&other;
 p.things.data[1]=0;check(!leader(c),"null roster slot does not count");p.things.data[1]=&other;
 other.type=BUILDING;check(!leader(c),"non-character object does not count");other.type=CHARACTER;
 c.player=true;g_playerLeaders=false;int before=p.things.reads;check(!leader(c)&&p.things.reads==before,"player exclusion avoids roster walk");g_playerLeaders=true;
 check(leader(c),"player leader with living squad remains supported");c.player=false;
 g_showLeaders=false;int oldReads=c.platoonReads;check(!leader(c)&&c.platoonReads==oldReads,"disabled stars do not query platoon");g_showLeaders=true;
 before=p.things.reads;check(!leader(other)&&p.things.reads==before,"non-leaders do not scan roster");
 p.things.forcedSize=2048;before=p.things.reads;check(!leader(c)&&p.things.reads==before,"malformed unbounded roster fails closed");p.things.forcedSize=-1;
 p.things.data.clear();join(p,other);Character second;join(p,second);check(!leader(c),"leader must itself be in the active roster");
 p.things.data.clear();join(p,c);join(p,other);before=p.things.reads;for(int i=0;i<100;++i)check(leader(c),"stable live squad remains marked");
 check(p.things.reads-before<=200,"normal two-member squad early-exits after two entries");
 std::printf("%d actual leader filter checks, %d failures\n",checks,failures);return failures?1:0;
}
