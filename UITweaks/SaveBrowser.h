#pragma once
#include "SaveBrowserData.h"

// The native MultiListBox and games vector stay in their original order.
// Only display indices are sorted. All file actions use the game's selection.
namespace UITSavePreviews
{
    namespace Browser
    {
        using namespace SaveBrowserData;
        using MyGUI::Widget;
        using MyGUI::Colour;
        using MyGUI::Button;
        using MyGUI::TextBox;
        using MyGUI::IntCoord;
        using MyGUI::EditBox;

        enum Action { None, NewFolder, Browse, Move, Remove, Import, Load, Close, Apply, Back };
        enum Native { Title, Games, Frame, Accept, CancelButton, Edit, Reset, ResetLabel, NativeCount };
        struct Row
        {
            Button *button,*mark;
            Widget *border,*fill;
            TextBox* cells[7];
            int index;
            Row():button(NULL),mark(NULL),index(-1){}
        };
        struct Original
        {
            PreviewWidgetRef ref;
            IntCoord coord;
            bool visible,allowed;
            void remember(Widget* w)
            {
                ref.set(w);
                if(w){coord=w->getCoord();visible=w->getVisible();allowed=w->getEnabled();}
            }
            void restore()
            {
                Widget* w=ref.get();
                if(w){w->setCoord(coord);w->setVisible(visible);w->setEnabled(allowed);}
                ref.reset();
            }
        };
        inline Widget* find(Widget* parent,const std::string& suffix)
        {
            for(size_t n=0;n<parent->getChildCount();++n)
            {
                Widget* child=parent->getChildAt(n);
                const std::string& id=child->getName();
                if(id.size()>=suffix.size()&&id.compare(id.size()-suffix.size(),suffix.size(),suffix)==0)return child;
            }
            return NULL;
        }

        struct View
        {
            PreviewWidgetRef window,left,side;
            Original original[NativeCount];
            IntCoord old;
            SaveBrowserData::Layout layout;
            bool save,active,hideAuto,descending,locking,redraw,refilter,catalogOK;
            unsigned generation;
            Reader* reader;
            MetadataCache metadata; // accessed only by the reader, joined before shutdown
            size_t next;
            std::vector<Slot> slots;
            std::vector<size_t> visible;
            std::set<size_t> marked;
            std::vector<Row> rows;
            Folders folders;
            std::string group;
            int column,offset,selected;
            Action overlay,action;
            TextBox* heading[7],*deleteCaption;
            Widget *arrows[7][5],*body;
            Button *head[7],*all,*hide,*browse,*create,*move,*remove,*importGame,*apply,*back;
            TextBox *count,*placeholder,*name,*kind,*info[7],*value[7],*notice,*hint;
            Widget* picker;
            MyGUI::ListBox* choices;
            MyGUI::ScrollBar* bar;
            EditBox *search,*folder;
            View():layout(0,0,120,false),save(false),active(false),hideAuto(false),descending(true),locking(false),
                redraw(false),refilter(false),catalogOK(false),generation(0),reader(NULL),next(0),column(6),offset(0),
                selected(-1),overlay(None),action(None),importGame(NULL),priorEnabled(false){}
            Widget* native(int n) const {return original[n].ref.get();}
            TextBox* label(Widget* p,int x,int y,int w,int h,const std::string& s="",bool right=false)
            {
                TextBox* t=p->createWidget<TextBox>("Kenshi_TextboxStandardText",IntCoord(x,y,w,h),MyGUI::Align::Default);
                t->setNeedMouseFocus(false);
                t->setTextAlign((right?MyGUI::Align::Right:MyGUI::Align::Left)|MyGUI::Align::VCenter);
                t->setCaption(s);
                return t;
            }
            Widget* surface(Widget* parent,int x,int y,int w,int h,const Colour& colour)
            {
                Widget* b=parent->createWidget<Widget>("WhiteSkin",IntCoord(x,y,w,h),MyGUI::Align::Default);
                b->setNeedMouseFocus(false);b->setColour(colour);return b;
            }
            void paint(Row& row,bool hover)
            {
                const bool on=row.index>=0&&row.index==selected;
                row.border->setColour(on?Colour(.79f,.67f,.46f):hover?Colour(.46f,.40f,.32f):Colour(.15f,.14f,.13f));
                row.fill->setColour(on?Colour(.26f,.20f,.145f):hover?Colour(.175f,.155f,.135f):Colour(.078f,.074f,.07f));
                const Colour ink=on?Colour(1,.93f,.77f):hover?Colour(.95f,.89f,.78f):Colour(.79f,.76f,.69f);
                for(int k=0;k<7;++k)row.cells[k]->setTextColour(ink);
            }
            void hoverRow(Widget* w,bool hover)
            {
                if(!active||locking||!window.get())return;
                for(size_t j=0;j<rows.size();++j)if(rows[j].button==w){paint(rows[j],hover);return;}
            }
            void enter(Widget* w,Widget*){hoverRow(w,true);}
            void leave(Widget* w,Widget*){hoverRow(w,false);}
            void key(Widget* w,MyGUI::KeyCode code,MyGUI::Char)
            {
                // Only an explicitly focused row owns Delete. Never poll global
                // keys or intercept editing in the search, save or folder field.
                if(code!=MyGUI::KeyCode::Delete||!active||locking||overlay!=None||action!=None||
                   !window.get()||!window.get()->getInheritedVisible()||selected<0||
                   MyGUI::InputManager::getInstance().getKeyFocusWidget()!=w)return;
                // Sorting can move a save to a different pooled button.
                // Keep the action on the highlighted, still visible slot.
                if(!remove->getEnabled())return;
                for(size_t j=0;j<rows.size();++j)
                    if(rows[j].index==selected){action=Remove;return;}
            }
            void wheel(Widget*,int delta)
            {
                if(!active||overlay!=None||!delta)return;
                offset+=delta>0?-3:3;redraw=true;
            }
            Button* button(Widget* p,int x,int y,int w,int h,const std::string& title,bool check=false)
            {
                Button* b=p->createWidget<Button>(check?"Kenshi_TickBoxSkin":"Kenshi_Button1",
                    IntCoord(x,y,w,h),MyGUI::Align::Default);
                b->setCaption(title);b->setNeedKeyFocus(false);
                b->eventMouseButtonClick+=MyGUI::newDelegate(this,&View::click);
                b->eventMouseWheel+=MyGUI::newDelegate(this,&View::wheel);
                return b;
            }
            EditBox* edit(Widget* p,int x,int y,int w)
            {
                EditBox* e=p->createWidget<EditBox>("Kenshi_EditBox",IntCoord(x,y,w,34),MyGUI::Align::Default);
                e->setMaxTextLength(80);
                return e;
            }
            void changed(EditBox*){if(!locking){refilter=true;offset=0;}}
            void scroll(MyGUI::ScrollBar*,size_t pos){if(!locking){offset=int(pos);redraw=true;}}
            bool matches(LoadSaveWindow* menu,int i) const
            {
                if(!menu||!menu->list||i<0||size_t(i)>=slots.size()||size_t(i)>=menu->games.size()||
                   menu->list!=native(Games)||size_t(i)>=menu->list->getItemCount())return false;
                const SaveInfo& s=menu->games[i];
                return s.name==slots[i].name&&FullPath(s.location+"/"+s.name)==slots[i].key&&!slots[i].key.empty();
            }
            void select(int i)
            {
                LoadSaveWindow* m=CurrentMenu();
                if(!matches(m,i))return;
                m->list->setIndexSelected(size_t(i));
                if(m->list->getIndexSelected()!=size_t(i))return;
                selected=i;selectionActive=true;
                if(!save&&native(Accept))native(Accept)->setEnabled(original[Accept].allowed);
                m->selectGame(m->list,size_t(i));
                if(window.get()&&CurrentMenu()==m&&matches(m,i))
                {
                    if(selectedPath!=slots[i].key)LoadPreview(slots[i].key);
                    const SaveInfo& s=m->games[i];
                    if(!slots[i].info.valid&&!s.version.empty())
                    {
                        Meta& d=slots[i].info;
                        d.faction=s.faction;d.area=s.area;d.day=s.days;d.cats=s.money;
                        d.people=s.size;d.version=s.version;d.valid=true;slots[i].index();
                    }
                    redraw=true;
                }
            }
            void click(Widget* w)
            {
                if(!active||!window.get()||locking||action!=None)return;
                if(w==back){action=Back;return;}
                if(w==apply){action=Apply;return;}
                if(overlay!=None)return;
                if(w==closeButton)action=Close;
                else if(w==create)action=NewFolder;
                else if(w==browse)action=Browse;
                else if(w==move)action=Move;
                else if(w==remove)action=Remove;
                else if(w==importGame)action=Import;
                else if(w==hide){hideAuto=!hideAuto;refilter=true;offset=0;}
                else if(w==all)
                {
                    if(marked.size()==visible.size())marked.clear();
                    else marked.insert(visible.begin(),visible.end());
                    redraw=true;
                }
                else
                {
                    for(int i=0;i<7;++i)if(head[i]==w)
                    {
                        descending=column==i?!descending:i==6;column=i;refilter=true;offset=0;return;
                    }
                    for(size_t j=0;j<rows.size();++j)
                    {
                        Row& r=rows[j];if(r.index<0)continue;
                        if(r.mark==w)
                        {
                            if(!marked.erase(r.index))marked.insert(r.index);
                            redraw=true;return;
                        }
                        if(r.button==w)
                        {
                            MyGUI::InputManager::getInstance().setKeyFocusWidget(w);
                            select(r.index);return;
                        }
                    }
                }
            }
            void acceptRow(Widget* w)
            {
                if(save||!active||overlay!=None||action!=None||!window.get()||selected<0)return;
                for(size_t j=0;j<rows.size();++j)
                    if(rows[j].button==w&&rows[j].index==selected&&matches(CurrentMenu(),selected)&&
                       CurrentMenu()->list->getIndexSelected()==size_t(selected))
                    {
                        Widget* load=native(Accept);
                        if(load&&load->getEnabled())action=Load;
                        return;
                    }
            }
            void dispose()
            {
                active=false;locking=true;
                if(reader)InterlockedExchange(&reader->stop,1);
                ++generation;
                if(inlineImage.get())inlineImage.get()->castType<MyGUI::ImageBox>()->setImageTexture("");
                inlineImage.reset();
                if(lower.get())MyGUI::Gui::getInstance().destroyWidget(lower.get());
                if(tools.get())MyGUI::Gui::getInstance().destroyWidget(tools.get());
                if(side.get())MyGUI::Gui::getInstance().destroyWidget(side.get());
                if(left.get())MyGUI::Gui::getInstance().destroyWidget(left.get());
                if(window.get())window.get()->setCoord(old);
                for(int i=0;i<NativeCount;++i)original[i].restore();
                window.reset();rows.clear();marked.clear();slots.clear();visible.clear();
                action=overlay=None;selected=-1;locking=false;
            }
            void stop()
            {
                if(reader)
                {
                    InterlockedExchange(&reader->stop,1);
                    typedef BOOL (WINAPI *CancelRead)(HANDLE);
                    CancelRead cancelRead=reinterpret_cast<CancelRead>(
                        GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"CancelSynchronousIo"));
                    if(cancelRead)cancelRead(reader->thread);
                    WaitForSingleObject(reader->thread,INFINITE);
                    CloseHandle(reader->thread);delete reader;reader=NULL;
                }
            }
            void shutdown()
            {
                stop();dispose();
                window.release();skipped.release();lower.release();tools.release();left.release();side.release();inlineImage.release();
                for(int i=0;i<NativeCount;++i)original[i].ref.release();
            }
            void pump()
            {
                if(reader)
                {
                    if(WaitForSingleObject(reader->thread,0)!=WAIT_OBJECT_0)return;
                    DWORD code=0;GetExitCodeThread(reader->thread,&code);
                    CloseHandle(reader->thread);
                    std::auto_ptr<Reader> done(reader);reader=NULL;
                    if(code)ErrorLog("UITweaks: save metadata read failed");
                    if(active&&done->generation==generation&&!done->stop)
                    {
                        for(size_t j=0;j<done->work.size();++j)
                        {
                            const Request& r=done->work[j];
                            if(r.index<slots.size()&&slots[r.index].key==r.key&&r.info.valid)slots[r.index].info=r.info;
                        }
                        // Sort once after the final batch so a partly read table
                        // does not move underneath a click.
                        if(next==slots.size())
                        {
                            for(size_t i=0;i<slots.size();++i)slots[i].index();
                            refilter=true;
                        }
                        redraw=true;
                    }
                }
                if(!active||next>=slots.size())return;
                std::auto_ptr<Reader> job(new Reader(generation,metadata));
                while(next<slots.size()&&job->work.size()<32)
                {
                    if(!slots[next].key.empty())job->work.push_back(Request(next,slots[next].key));
                    ++next;
                }
                job->thread=reinterpret_cast<HANDLE>(_beginthreadex(NULL,0,Reader::run,job.get(),0,NULL));
                if(!job->thread){ErrorLog("UITweaks: cannot start save metadata reader");next=slots.size();return;}
                reader=job.release();
            }
            void populate(LoadSaveWindow* m)
            {
                if(reader)InterlockedExchange(&reader->stop,1);
                ++generation;next=0;selected=-1;offset=0;marked.clear();
                slots.clear();slots.resize(m->games.size());
                for(size_t i=0;i<slots.size();++i)
                {
                    const SaveInfo& s=m->games[i];Slot& row=slots[i];
                    row.key=FullPath(s.location+"/"+s.name);
                    row.location=s.location;row.name=s.name;row.time=s.time;
                    const auto f=folders.members.find(row.key);
                    if(f!=folders.members.end())row.folder=f->second;
                    if(!s.version.empty())
                    {
                        row.info.area=s.area;row.info.version=s.version;row.info.faction=s.faction;
                        row.info.day=s.days;row.info.people=s.size;row.info.cats=s.money;row.info.valid=true;
                    }
                    __time64_t seconds=s.time;
                    if(seconds>116444736000000000LL)seconds=seconds/10000000-11644473600LL;
                    else if(seconds>1000000000000LL)seconds/=1000;
                    struct tm when={};char date[48]={};
                    if(seconds>0&&seconds<32535215999LL&&_localtime64_s(&when,&seconds)==0)
                        strftime(date,sizeof(date),"%Y-%m-%d %H:%M",&when);
                    row.date=date;
                    if(row.date.empty()&&i<m->list->getItemCount()&&m->list->getColumnCount()>1)
                        row.date=m->list->getSubItemNameAt(1,i).asUTF8();
                    row.index();
                }
                if(!save)native(Accept)->setEnabled(false);
                Hide();refilter=true;
            }


            PreviewWidgetRef lower,tools,skipped;
            Button* closeButton;
            bool priorEnabled;
            bool open(LoadSaveWindow* m,bool saving,const SaveBrowserData::Layout& plan)
            {
                Widget* p=m->mMainWidget;
                Widget* frame=NULL;
                for(size_t i=0;i<p->getChildCount();++i)
                    if(find(p->getChildAt(i),"InfoPanel")){frame=p->getChildAt(i);break;}
                Widget* controls[NativeCount]={find(p,"lbTitle"),m->list,frame,find(p,saving?"SaveButton":"LoadButton"),
                    find(p,"CancelButton"),find(p,"SaveEditBox"),find(p,"ResetTickBox"),find(p,"lbResetSquadPosition")};
                for(int i=0;i<NativeCount;++i)
                    if((i<=CancelButton||(saving?i==Edit:i>=Reset))&&(!controls[i]||controls[i]->getParent()!=p))return false;
                layout=plan;save=saving;locking=true;
                catalogOK=folders.load();if(!catalogOK){folders=Folders();ErrorLog("UITweaks: invalid save folder catalog");}
                group.clear();hideAuto=false;column=6;descending=true;
                window.set(p);old=p->getCoord();
                for(int i=0;i<NativeCount;++i)original[i].remember(controls[i]);
                const MyGUI::IntSize view=MyGUI::RenderManager::getInstance().getViewSize();
                const IntCoord absolute=p->getAbsoluteCoord();
                const int w=layout.left,r=layout.side,x=w+32,y=layout.actions;
                native(Games)->setVisible(false);native(Frame)->setVisible(false);
                p->setCoord(old.left-absolute.left+(view.width-layout.w)/2,old.top-absolute.top+(view.height-layout.h)/2,layout.w,layout.h);
                native(Title)->setCoord(16,10,w/2,36);
                native(Accept)->setCoord(x,y+38,r,42);
                native(CancelButton)->setCoord(x,layout.h-51,r,36);
                if(save)native(Edit)->setCoord(16,layout.h-54,w,38);
                else
                {
                    native(Reset)->setCoord(x,y,32,32);
                    native(ResetLabel)->setCoord(x+34,y,r-34,32);
                }
                left.set(p->createWidget<Widget>("PanelEmpty",IntCoord(16,0,w,layout.top+layout.body),MyGUI::Align::Default));
                Widget* table=left.get();
                const Colour dark(.067f,.063f,.059f),edge(.215f,.193f,.165f);
                surface(table,0,85,w,layout.top+layout.body-85,edge);
                surface(table,1,86,w-2,layout.top+layout.body-87,dark);
                search=edit(table,w*2/3,12,w-w*2/3-6);
                label(table,w/2,12,w/6-6,34,Tr("Search"),true);
                search->eventEditTextChange+=MyGUI::newDelegate(this,&View::changed);
                create=button(table,0,51,(std::min)(210,w/3),32,Tr("+ New folder"));
                const int start=create->getWidth()+6;
                browse=button(table,start,51,(std::min)(300,w*2/3-start),32,"");
                count=label(table,w*2/3,51,w-w*2/3-28,32,"",true);
                all=button(table,1,89,28,28,"",true);
                for(int k=0;k<7;++k)
                {
                    const int width=layout.col(k+1)-layout.col(k);
                    head[k]=button(table,layout.col(k),87,width,32,"");
                    const bool numeric=k>=2&&k!=5;
                    const int pad=w>=1000?14:7;
                    heading[k]=label(head[k],numeric?14:pad,0,width-pad-14,32,"",numeric);
                    for(int n=0;n<5;++n)
                        arrows[k][n]=surface(head[k],0,0,1,1,Colour(.95f,.80f,.53f));
                }
                bar=table->createWidget<MyGUI::ScrollBar>("Kenshi_ScrollBarV",IntCoord(w-26,layout.top,26,layout.body),MyGUI::Align::Default);
                bar->setScrollPage(1);bar->setScrollViewPage(layout.count);bar->setScrollWheelPage(3);
                bar->eventScrollChangePosition+=MyGUI::newDelegate(this,&View::scroll);
                table->eventMouseWheel+=MyGUI::newDelegate(this,&View::wheel);
                body=table->createWidget<Widget>("PanelEmpty",IntCoord(0,layout.top,w-27,layout.body),MyGUI::Align::Default);
                body->eventMouseWheel+=MyGUI::newDelegate(this,&View::wheel);
                rows.resize(layout.count);
                for(int i=0;i<layout.count;++i)
                {
                    Row& row=rows[i];int top=i*layout.row;
                    row.mark=button(body,1,top+(layout.row-30)/2,28,28,"",true);
                    row.button=button(body,32,top,w-60,layout.row-3,"");
                    row.button->setNeedKeyFocus(true);
                    row.button->eventKeyButtonPressed+=MyGUI::newDelegate(this,&View::key);
                    row.button->eventMouseSetFocus+=MyGUI::newDelegate(this,&View::enter);
                    row.button->eventMouseLostFocus+=MyGUI::newDelegate(this,&View::leave);
                    row.border=surface(row.button,0,0,w-60,layout.row-3,edge);
                    row.fill=surface(row.button,1,1,w-62,layout.row-5,dark);
                    row.button->eventMouseButtonDoubleClick+=MyGUI::newDelegate(this,&View::acceptRow);
                    for(int k=0;k<7;++k)
                    {
                        const int pad=w>=1000?14:7;
                        row.cells[k]=label(row.button,layout.col(k)-32+pad,0,layout.col(k+1)-layout.col(k)-2*pad,layout.row-3,"",k>=2&&k!=5);
                    }
                }
                tools.set(p->createWidget<Widget>("PanelEmpty",IntCoord(x,10,r,36),MyGUI::Align::Default));
                hide=button(tools.get(),0,2,30,30,"",true);
                label(tools.get(),34,0,r-72,34,Tr("Hide autosaves"));
                closeButton=button(tools.get(),r-34,0,34,34,"X");
                side.set(p->createWidget<Widget>("Kenshi_GenericTextBox",IntCoord(x,51,r,y-56),MyGUI::Align::Default));
                Widget* card=side.get();
                surface(card,0,0,r,y-56,edge);
                surface(card,1,1,r-2,y-58,dark);
                surface(card,6,6,r-12,layout.preview+4,edge);
                surface(card,7,7,r-14,layout.preview+2,Colour(.04f,.04f,.04f));
                placeholder=label(card,8,8,r-16,layout.preview,Tr("No screenshot"));
                placeholder->setTextAlign(MyGUI::Align::Center);
                inlineImage.set(card->createWidget<MyGUI::ImageBox>("ImageBox",IntCoord(8,8,r-16,layout.preview),MyGUI::Align::Default));
                int pos=layout.preview+12;
                name=label(card,10,pos,r-20,28);
                kind=label(card,10,pos+27,r-20,22);
                const char* keys[]={Tr("Game time"),Tr("Version"),Tr("Saved"),Tr("Faction"),Tr("Squad size"),Tr("Money"),Tr("Location")};
                int step=(std::min)(32,(y-56-pos-55)/7);
                for(int i=0;i<7;++i)
                {
                    info[i]=label(card,10,pos+52+i*step,r*39/100-10,step,keys[i]);
                    value[i]=label(card,r*39/100,pos+52+i*step,r-r*39/100-10,step,"",true);
                }
                lower.set(p->createWidget<Widget>("PanelEmpty",IntCoord(x,y+84,r,76),MyGUI::Align::Default));
                importGame=NULL;
                if(!saving&&au&&au->titleScreen)importGame=button(lower.get(),0,0,r,35,Tr("Import game..."));
                move=button(lower.get(),0,39,r/2-2,34,Tr("Move..."));
                remove=button(lower.get(),r/2+2,39,r-r/2-2,34,"");
                deleteCaption=label(remove,0,0,remove->getWidth(),34,Tr("Delete"));
                deleteCaption->setTextAlign(MyGUI::Align::Center);
                const int pw=(std::min)(480,w-24);
                picker=table->createWidget<Widget>(MyGUI::WidgetStyle::Overlapped,"Kenshi_FloatingPanelSkin",
                    IntCoord((w-pw)/2,layout.top+(layout.body-300)/2,pw,300),MyGUI::Align::Default);
                hint=label(picker,16,10,pw-32,32);
                choices=picker->createWidget<MyGUI::ListBox>("Kenshi_ListBoxEmpty",IntCoord(16,48,pw-32,156),MyGUI::Align::Default);
                folder=edit(picker,16,52,pw-32);
                notice=label(picker,16,206,pw-32,32);
                apply=button(picker,16,246,pw/2-20,36,Tr("Apply"));
                back=button(picker,pw/2+4,246,pw/2-20,36,Tr("Cancel"));
                picker->setVisible(false);
                active=true;locking=false;populate(m);
                return true;
            }
            void showPicker(Action mode)
            {
                if(overlay==None)priorEnabled=native(Accept)->getEnabled();
                // MyGUI batches font and skin draws separately. Never let
                // table text share the picker area, even on flat UI skins.
                overlay=mode;body->setVisible(mode==None);picker->setVisible(mode!=None);
                if(save)native(Edit)->setEnabled(mode==None&&original[Edit].allowed);
                native(Accept)->setEnabled(mode==None&&priorEnabled);
                search->setEnabled(mode==None);bar->setEnabled(mode==None);
                if(mode==None)return;
                hint->setCaption(mode==NewFolder?Tr("Folder name"):mode==Move?Tr("Move to folder"):Tr("Choose folder"));
                notice->setCaption("");folder->setOnlyText("");folder->setVisible(mode==NewFolder);
                choices->setVisible(mode!=NewFolder);choices->removeAllItems();
                choices->addItem(mode==Move?Tr("No folder"):Tr("All saves"));
                for(auto it=folders.names.begin();it!=folders.names.end();++it)choices->addItem(*it);
                choices->setIndexSelected(0);
                if(mode==NewFolder)MyGUI::InputManager::getInstance().setKeyFocusWidget(folder);
            }
            void applyPicker()
            {
                const size_t n=choices->getIndexSelected();
                if(overlay==None||n>=choices->getItemCount())return;
                const std::string target=n?choices->getItemNameAt(n).asUTF8():"";
                if(overlay==Browse)group=target;
                else
                {
                    Folders changed=folders;
                    if(overlay==NewFolder)
                    {
                        const std::string text=clean(folder->getOnlyText().asUTF8());
                        if(text.empty()||text.find_first_of("\t\r\n")!=std::string::npos||!changed.names.insert(text).second)
                        {notice->setCaption(Tr("Enter a unique folder name"));return;}
                    }
                    else
                    {
                        std::set<size_t> ids=marked;
                        if(ids.empty()&&selected>=0)ids.insert(size_t(selected));
                        for(auto i=ids.begin();i!=ids.end();++i)
                        {
                            if(*i>=slots.size()||slots[*i].key.empty())return;
                            if(n)changed.members[slots[*i].key]=target;
                            else changed.members.erase(slots[*i].key);
                        }
                    }
                    if(!catalogOK||!changed.write()){ErrorLog("UITweaks: cannot write save folders");notice->setCaption(Tr("Cannot save folders"));return;}
                    folders=changed;
                    for(size_t i=0;i<slots.size();++i)
                    {
                        const auto it=folders.members.find(slots[i].key);
                        slots[i].folder=it==folders.members.end()?"":it->second;slots[i].index();
                    }
                }
                marked.clear();showPicker(None);offset=0;refilter=true;
            }


            void render(LoadSaveWindow* m)
            {
                locking=true;
                if(refilter)
                {
                    filter(slots,visible,search->getOnlyText().asUTF8(),group,hideAuto,column,descending);
                    std::set<size_t> keep;
                    if(!marked.empty())for(size_t i=0;i<visible.size();++i)
                        if(marked.count(visible[i]))keep.insert(visible[i]);
                    marked.swap(keep);
                    if(selected>=0&&std::find(visible.begin(),visible.end(),size_t(selected))==visible.end())
                    {
                        selected=-1;Hide();m->list->clearIndexSelected();
                        if(save)native(Edit)->castType<EditBox>()->setOnlyText("");
                        else {native(Accept)->setEnabled(false);priorEnabled=false;}
                    }
                    refilter=false;
                }
                const int total=int(visible.size()),limit=(std::max)(0,total-layout.count);
                offset=(std::max)(0,(std::min)(limit,offset));
                hide->setStateSelected(hideAuto);
                all->setStateSelected(total>0&&marked.size()==visible.size());
                count->setCaption(std::string(Tr("Saves"))+": "+number(total)+" / "+number(int(slots.size())));
                browse->setCaption(group.empty()?std::string(Tr("All saves")):group);
                const char* cols[]={Tr("Name"),Tr("Faction"),Tr("Money"),Tr("Squad"),Tr("Days"),Tr("Location"),Tr("Date")};
                for(int k=0;k<7;++k)
                {
                    heading[k]->setCaption(cols[k]);
                    const bool right=k>=2&&k!=5;
                    const int margin=layout.left>=1000?14:7;
                    const int center=right?(std::max)(8,head[k]->getWidth()-margin-heading[k]->getTextSize().width-9):
                        (std::min)(head[k]->getWidth()-8,margin+heading[k]->getTextSize().width+9);
                    for(int n=0;n<5;++n)
                    {
                        arrows[k][n]->setVisible(k==column);
                        if(k==column)arrows[k][n]->setCoord(center-n,14+(descending?4-n:n),2*n+1,1);
                    }
                }
                bar->setVisible(limit>0);
                if(limit>0)
                {
                    bar->setScrollRange(limit+1);bar->setScrollPosition(offset);
                    bar->setTrackSize((std::max)(16,(layout.body-52)*layout.count/total));
                }
                for(int j=0;j<layout.count;++j)
                {
                    Row& row=rows[j];
                    const int at=offset+j;
                    row.index=at<total?int(visible[at]):-1;
                    row.button->setVisible(at<total);row.mark->setVisible(at<total);
                    if(at>=total)continue;
                    const Slot& s=slots[row.index];const Meta& d=s.info;
                    paint(row,MyGUI::InputManager::getInstance().getMouseFocusWidget()==row.button);
                    row.mark->setStateSelected(marked.count(row.index)!=0);
                    row.cells[0]->setCaption(s.name);row.cells[1]->setCaption(d.faction);
                    row.cells[2]->setCaption(d.valid?money(d.cats):"");
                    row.cells[3]->setCaption(d.valid?number(d.people):"");
                    row.cells[4]->setCaption(d.valid?number(d.day):"");
                    row.cells[5]->setCaption(d.area);
                    row.cells[6]->setCaption(layout.col(7)-layout.col(6)<155?s.date.substr(0,10):s.date);
                }
                const bool valid=selected>=0&&matches(m,selected)&&m->list->getIndexSelected()==size_t(selected);
                const bool single=valid&&(marked.empty()||(marked.size()==1&&marked.count(selected)));
                create->setEnabled(catalogOK);move->setEnabled(catalogOK&&(valid||!marked.empty()));
                deleteCaption->setTextColour(single?Colour(1.f,.31f,.22f):Colour(.57f,.30f,.26f));
                remove->setEnabled(single);if(importGame)importGame->setEnabled(single);
                placeholder->setVisible(!valid||!texture);
                inlineImage.get()->setVisible(valid&&texture);
                for(int j=0;j<7;++j){info[j]->setVisible(valid);value[j]->setVisible(valid);}
                if(valid)
                {
                    const Slot& s=slots[selected];const Meta& d=s.info;
                    name->setCaption(s.name);kind->setCaption(s.folder.empty()?"Kenshi":"Kenshi / "+s.folder);
                    value[0]->setCaption(d.valid?std::string(Tr("Day"))+" "+number(d.day)+"  "+d.clock:"");
                    value[1]->setCaption(d.version);value[2]->setCaption(s.date);
                    value[3]->setCaption(d.faction);value[4]->setCaption(d.valid?number(d.people):"");
                    value[5]->setCaption(d.valid?money(d.cats):"");value[6]->setCaption(d.area);
                    if(texture)
                    {
                        const int w=layout.side-16,h=layout.preview;
                        SavePreviewPolicy::Size fit=SavePreviewPolicy::Fit(texture->getWidth(),texture->getHeight(),w,h);
                        inlineImage.get()->setCoord(8+(w-int(fit.width))/2,8+(h-int(fit.height))/2,fit.width,fit.height);
                    }
                }
                else {name->setCaption("");kind->setCaption("");}
                locking=false;redraw=false;
            }
            void beginImport(SaveManager* sm)
            {
                const std::string path=slots[selected].key;
                dispose();Hide();sm->hide();sm->showImport();
                LoadSaveWindow* m=reinterpret_cast<LoadSaveWindow*>(sm->importMenu);
                if(!m||!m->list)return;
                for(size_t i=0;i<m->games.size()&&i<m->list->getItemCount();++i)
                {
                    const SaveInfo& s=m->games[i];
                    if(FullPath(s.location+"/"+s.name)!=path)continue;
                    m->list->setIndexSelected(i);m->selectGame(m->list,i);break;
                }
            }
            void tick()
            {
                Widget* p=root.get();
                bool present=enabled&&p&&p->getVisible()&&p->getInheritedVisible();
                if(active&&(!present||window.get()!=p))
                {
                    dispose();Hide();
                }
                if(!present){skipped.reset();if(reader)pump();return;}
                if(!active&&skipped.get()==p){if(reader)pump();return;}
                LoadSaveWindow* m=CurrentMenu();
                if(!m||!m->list){if(active)dispose();if(reader)pump();return;}
                if(!active)
                {
                    const bool saving=m==reinterpret_cast<LoadSaveWindow*>(SaveManager::getSingleton()->saveMenu);
                    const MyGUI::IntSize v=MyGUI::RenderManager::getInstance().getViewSize();
                    SaveBrowserData::Layout plan(v.width,v.height,dialogHeightPercent,saving);
                    if(!plan.usable()||!open(m,saving,plan))
                    {
                        skipped.set(p);
                        if(debug)DebugLog("UITweaks: keeping native save list for current screen or layout");
                        return;
                    }
                    if(debug)DebugLog("UITweaks: opened save browser, slots="+number(int(slots.size())));
                }
                if(!left.get()||!side.get()||!inlineImage.get()||!lower.get()||!tools.get()||!native(Accept)||
                   !native(CancelButton)||native(Games)!=m->list||(save&&!native(Edit)))
                {dispose();return;}
                if(m->games.size()!=slots.size()||(selected>=0&&(m->games[selected].name!=slots[selected].name||
                    m->games[selected].location!=slots[selected].location||m->list->getIndexSelected()!=size_t(selected))))
                {
                    if(overlay!=None)showPicker(None);
                    action=None;populate(m);
                }
                pump();
                const Action pendingAction=action;action=None;
                if(pendingAction==Load&&overlay==None&&!save&&matches(m,selected)&&
                   m->list->getIndexSelected()==size_t(selected)&&native(Accept)->getEnabled())
                {
                    Widget* load=native(Accept);
                    load->eventMouseButtonClick(load);return;
                }
                if(pendingAction==Close)
                {
                    Widget* cancel=native(CancelButton);
                    cancel->eventMouseButtonClick(cancel);return;
                }
                if(pendingAction==Back)showPicker(None);
                if(pendingAction==NewFolder||pendingAction==Move||pendingAction==Browse)showPicker(pendingAction);
                if(pendingAction==Apply)applyPicker();
                if((pendingAction==Remove||pendingAction==Import)&&overlay==None&&matches(m,selected)&&
                   m->list->getIndexSelected()==size_t(selected)&&(marked.empty()||(marked.size()==1&&marked.count(selected))))
                {
                    if(pendingAction==Remove)m->keyPressed(m->list,MyGUI::KeyCode::Delete,0);
                    else if(importGame&&au&&au->titleScreen)beginImport(SaveManager::getSingleton());
                    return;
                }
                if(redraw||refilter||imageChanged)render(m);
                imageChanged=false;
            }
        };
        static View view;
        static void update()
        {
            if((!view.active&&!view.reader&&(!enabled||!root.get()))||!OnMain())return;
            try{view.tick();}
            catch(...)
            {
                enabled=false;
                try{view.dispose();Hide();}catch(...){}
                ErrorLog("UITweaks: save browser error, reverting to native dialog");
            }
        }
        static void shutdown(){view.shutdown();}
        static void stop(){view.stop();}
    }
}
