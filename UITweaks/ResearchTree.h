#pragma once
// Included once inside UITweaks' private namespace. The native tab still owns
// both description panels, the desk warning, and the reorderable queue.
namespace ResearchTree
{
    using MyGUI::Widget;
    using MyGUI::Button;
    using MyGUI::TextBox;
    using MyGUI::IntCoord;
    using MyGUI::Colour;
    using ResearchView::Camera;
    enum State { Ready, Done, Queued, Missing, Blocked, StateCount };
    enum Command { Mode, Back, Forward, Minus, Fit, Plus, Actual, Icons, Levels,
                   Add, Previous, Next, Jump, Commands, Categories = Commands,
                   Card = Categories+12 };
    struct Entry
    {
        std::string id, name, texture;
        bool iconChecked, checked;
        State cached;
        DWORD checkedAt;
        std::string status;
        Entry(GameData* d) : id(d->stringID), name(d->name), iconChecked(false), checked(false), cached(Blocked), checkedAt(0) {}
    };
    struct Tile
    {
        Button* box;
        Widget* line;
        TextBox *name, *status;
        MyGUI::ImageBox* image;
        int index;
        Tile() : box(NULL), line(NULL), name(NULL), status(NULL), image(NULL), index(-1) {}
    };

    std::string number(int n)
    {
        char s[32];
        sprintf_s(s, "%d", n);
        return s;
    }

    const char* stateText(State s)
    {
        switch (s)
        {
        case Ready: return Tr("Available");
        case Done: return Tr("Completed");
        case Queued: return Tr("Queued");
        case Missing: return Tr("Missing materials");
        default: return Tr("Locked");
        }
    }

    Colour colour(State s)
    {
        switch (s)
        {
        case Ready: return Colour(.98f,.80f,.44f);
        case Done: return Colour(.54f,.80f,.52f);
        case Queued: return Colour(.45f,.79f,.97f);
        case Missing: return Colour(.99f,.49f,.42f);
        default: return Colour(.64f,.63f,.60f);
        }
    }

    State state(Research* tech, GameData* d)
    {
        if (!d) return Blocked;
        if (tech->isFinished(d)) return Done;
        if (tech->isInQueue(d)) return Queued;
        if (tech->needsATechBench(d)>0 || !tech->checkRequirements(d,true,false)) return Blocked;
        return tech->canPayCosts(d) ? Ready : Missing;
    }

    struct Tree
    {
        // Only these roots can be destroyed by the vanilla UI independently.
        WidgetRef root, toggle, types, blueprints, heading, title;
        bool savedVisible[4], hidden, active, failed, list, icons, levels, dragging;
        bool dirty, relayout, fit, rebuild;
        int category, first, selected, focused, relation, pending, pressed, lastX, lastY;
        DWORD refresh, lastIcon;
        bool iconWork;
        Research* owner; // identity only, never dereferenced
        Widget *canvas, *wires, *cards;
        Button* controls[Card];
        TextBox* legend[StateCount];
        TextBox* help;
        std::vector<TextBox*> tiers;
        std::vector<Widget*> segments;
        std::vector<Tile> tiles;
        std::vector<ResearchGraph::Node> nodes;
        std::vector<Entry> entries;
        std::vector<std::string> categories;
        std::vector<int> lineage, columnLevels;
        ResearchGraph::Layout layout;
        Camera camera;

        Tree() : hidden(false), active(false), failed(false), list(false), icons(false), levels(false),
            dragging(false), dirty(true), relayout(true), fit(true), rebuild(true), category(0), first(0),
            selected(-1), focused(-1), relation(0), pending(-1), pressed(-1), lastX(0), lastY(0), refresh(0), lastIcon(0), iconWork(false),
            owner(NULL), canvas(NULL), wires(NULL), cards(NULL) {}

        void native(bool hide)
        {
            if (hidden == hide) return;
            Widget* targets[] = { types.get(),blueprints.get(),heading.get(),title.get() };
            for (int i=0;i<4;++i)
            {
                if (!targets[i]) continue;
                if (hide) savedVisible[i]=targets[i]->getVisible();
                targets[i]->setVisible(hide ? false : savedVisible[i]);
            }
            hidden=hide;
        }

        void close()
        {
            if (root.get()) root.get()->setVisible(false);
            if (toggle.get()) toggle.get()->setVisible(false);
            native(false);
            active=dragging=false;
            pending=-1;
            rebuild=true;
            owner=NULL;
        }

        GameData* data(int i) const
        {
            return i<0 || i>=int(entries.size()) ? NULL : ou->gamedata.getData(entries[i].id,RESEARCH);
        }

        std::string groupName(GameData* d) const
        {
            const auto cat=d->sdata.find("category");
            if (cat==d->sdata.end() || cat->second.find_first_not_of(" \t\r\n")==std::string::npos)
                return Tr("Other");
            return cat->second;
        }

        static bool byName(const Entry& a,const Entry& b)
        {
            return a.name!=b.name ? a.name<b.name : a.id<b.id;
        }

        void snapshot()
        {
            // GameData is rebuilt on changing worlds. Only strings and integer
            // indices survive this pass. Never cache ResearchItem* or queue iterators.
            static lektor<GameData*> records;
            records.clear();
            ou->gamedata.getDataOfType(records,RESEARCH);
            const bool initial=categories.empty();
            const std::string previous = category>0 && category<int(categories.size()) ? categories[category] : "";
            categories.clear();
            categories.push_back(Tr("All"));
            nodes.clear();
            entries.clear();
            std::map<std::string,int> ids;
            std::map<std::string,int> groups;
            for (uint32_t n=0;n<records.size();++n)
            {
                GameData* d=records[n];
                if (!d || d->stringID.empty() || d->name.empty()) continue;
                const auto bp=d->bdata.find("blueprint only");
                if (bp!=d->bdata.end() && bp->second) continue;
                const auto removed=d->bdata.find("REMOVED");
                if (removed!=d->bdata.end() && removed->second) continue;
                if (!ids.insert(std::make_pair(d->stringID,0)).second) continue;
                groups[groupName(d)]=0;
                entries.push_back(Entry(d));
            }
            records.clear();
            std::sort(entries.begin(),entries.end(),byName);
            nodes.resize(entries.size());
            for (int i=0;i<int(entries.size());++i) ids[entries[i].id]=i;
            category=0;
            for (auto g=groups.begin();g!=groups.end();++g)
            {
                g->second=int(categories.size());
                categories.push_back(g->first);
                if (g->first==previous || (initial && (_stricmp(g->first.c_str(),"Core")==0 ||
                    g->first==Tr("Core")))) category=g->second;
            }
            for (int i=0;i<int(nodes.size());++i)
            {
                GameData* d=data(i);
                if (!d) continue;
                const auto lv=d->idata.find("level");
                nodes[i].level=lv!=d->idata.end() ? lv->second : 0;
                nodes[i].category=groups[groupName(d)];
                const auto refs=d->getReferenceListIfExists("requirements");
                if (!refs) continue;
                for (size_t j=0;j<refs->size();++j)
                {
                    if ((*refs)[j].values.value[0]==INT_MAX) continue;
                    const auto parent=ids.find((*refs)[j].sid);
                    if (parent!=ids.end() && parent->second!=i) nodes[i].parents.push_back(parent->second);
                }
            }
            if (g_debug) DebugLog("UITweaks: research tree, technologies = "+number(int(entries.size())));
            for (size_t j=0;j<tiles.size();++j) tiles[j].index=-1;
            pressed=selected=focused=-1;
            pending=-1;
            relation=0;
            first=category<ResearchView::Strip(root.get()->getWidth()).page ? 0 : category;
            lineage.assign(nodes.size(),0);
            rebuild=false;
            relayout=dirty=fit=true;
        }

        void arrange()
        {
            std::vector<bool> shown(nodes.size(),true);
            if (category)
                for (size_t i=0;i<nodes.size();++i) shown[i]=nodes[i].category==category;
            layout=ResearchGraph::arrange(nodes,shown);
            columnLevels.assign(layout.cols,0);
            for (size_t i=0;i<nodes.size();++i)
                if (layout.pos[i].col>=0) columnLevels[layout.pos[i].col]=nodes[i].level;
            relayout=false;
            dirty=true;
        }

        TextBox* text(Widget* parent)
        {
            TextBox* t=parent->createWidget<TextBox>("Kenshi_TextboxStandardText",
                IntCoord(0,0,1,1),MyGUI::Align::Default);
            t->setNeedMouseFocus(false);
            t->setTextAlign(MyGUI::Align::Center);
            return t;
        }

        Widget* bar(Widget* parent)
        {
            Widget* w=parent->createWidget<Widget>("WhiteSkin",IntCoord(0,0,1,1),MyGUI::Align::Default);
            w->setNeedMouseFocus(false);
            return w;
        }

        void press(Widget* sender,int x,int y,MyGUI::MouseButton key)
        {
            pressed=key==MyGUI::MouseButton::Left ? hit(sender) : -1;
            dragging=key==MyGUI::MouseButton::Middle;
            lastX=x;
            lastY=y;
        }
        void release(Widget*,int,int,MyGUI::MouseButton) { dragging=false; }
        void drag(Widget*,int x,int y,MyGUI::MouseButton key)
        {
            if (!dragging || key!=MyGUI::MouseButton::Middle) return;
            camera.x+=x-lastX;
            camera.y+=y-lastY;
            lastX=x;
            lastY=y;
            dirty=true;
        }
        void wheel(Widget*,int delta)
        {
            if (!delta || !root.get()) return;
            const auto mouse=MyGUI::InputManager::getInstance().getMousePosition();
            const auto origin=canvas->getAbsolutePosition();
            camera.zoomAt(camera.zoom*(delta>0 ? 1.15 : 1/1.15),mouse.left-origin.left,mouse.top-origin.top-24);
            dirty=true;
        }

        void bind(Widget* w)
        {
            w->eventMouseButtonPressed+=MyGUI::newDelegate(this,&Tree::press);
            w->eventMouseButtonReleased+=MyGUI::newDelegate(this,&Tree::release);
            w->eventMouseDrag+=MyGUI::newDelegate(this,&Tree::drag);
            w->eventMouseWheel+=MyGUI::newDelegate(this,&Tree::wheel);
        }

        int hit(Widget* w) const
        {
            for (size_t k=0;k<tiles.size();++k)
                if (w==tiles[k].box && tiles[k].index<int(entries.size())) return tiles[k].index;
            return -1;
        }
        void click(Widget* w)
        {
            if (!active || !root.get()) return;
            for (int k=0;k<Card;++k)
                if (controls[k]==w) { pending=k; return; }
            int i=hit(w);
            if (i>=0 && pressed==i) pending=Card+i;
        }
        void doubleClick(Widget* w)
        {
            if (!active || !root.get()) return;
            const int i=hit(w);
            if (i>=0 && i==pressed && i==selected) pending=Add;
        }

        Button* button(Widget* parent)
        {
            Button* b=parent->createWidget<Button>("Kenshi_Button1",IntCoord(0,0,1,1),MyGUI::Align::Default);
            b->setNeedKeyFocus(false);
            b->eventMouseButtonClick+=MyGUI::newDelegate(this,&Tree::click);
            return b;
        }

        void create(Widget* tab)
        {
            tiles.clear();
            tiers.clear();
            segments.clear();
            Widget* panel=tab->createWidget<Widget>("WhiteSkin",IntCoord(0,0,1,1),MyGUI::Align::Default);
            root.set(panel);
            panel->setVisible(false);
            panel->setColour(Colour(.105f,.105f,.105f));
            canvas=panel->createWidget<Widget>("WhiteSkin",IntCoord(0,0,1,1),MyGUI::Align::Default);
            canvas->setColour(Colour(.075f,.075f,.075f));
            bind(canvas);
            wires=canvas->createWidget<Widget>("PanelEmpty",IntCoord(0,0,1,1),MyGUI::Align::Default);
            wires->setNeedMouseFocus(false);
            cards=canvas->createWidget<Widget>("PanelEmpty",IntCoord(0,24,1,1),MyGUI::Align::Default);
            bind(cards);
            for (int k=1;k<Card;++k) controls[k]=button(panel);
            for (int k=0;k<StateCount;++k) legend[k]=text(panel);
            help=text(panel);
            rebuild=true;
        }
        void place(int k,int x,int y,int w,int h,const std::string& caption,bool lit=false)
        {
            Button* b=controls[k];
            b->setCoord(x,y,w,h);
            b->setCaption(caption);
            b->setTextAlign(MyGUI::Align::Center);
            b->setTextColour(lit ? Colour(1.f,.82f,.40f) : Colour(.82f,.81f,.77f));
            b->setVisible(true);
        }

        int parentIndex() const
        {
            if (selected<0 || nodes[selected].parents.empty()) return -1;
            return nodes[selected].parents[relation];
        }

        void strip(int w,int h)
        {
            const ResearchView::Strip rail(w);
            first=std::max(0,std::min(first,int(categories.size())-rail.page));
            place(Back,0,0,rail.arrow,28,"<");
            place(Forward,w-rail.arrow,0,rail.arrow,28,">");
            for (int k=0;k<12;++k)
            {
                if (k<rail.page && first+k<int(categories.size()))
                    place(Categories+k,rail.arrow+k*rail.slot,0,rail.slot,28,categories[first+k],category==first+k);
                else controls[Categories+k]->setVisible(false);
            }
            place(Minus,0,29,30,27,"-");
            place(Fit,30,29,105,27,Tr("Fit"));
            place(Plus,135,29,30,27,"+");
            place(Actual,165,29,58,27,number(int(camera.zoom*100+.5))+"%");
            const int size=(w-223)/3;
            place(Icons,223,29,size,27,Tr("Icons"),icons);
            place(Levels,223+size,29,size,27,Tr("Levels"),levels);
            place(Add,223+2*size,29,w-223-2*size,27,Tr("Queue"));

            const int p=parentIndex();
            const int footer=h-49;
            help->setVisible(p<0);
            if (p<0)
            {
                help->setCoord(0,footer,w,26);
                if (focused<0) help->setCaption(Tr("Middle drag to pan, wheel to zoom, double-click to queue"));
            }
            if (p>=0)
            {
                place(Previous,0,footer,32,26,"<");
                place(Next,w-32,footer,32,26,">");
                place(Jump,32,footer,w-64,26,std::string(Tr("Prerequisite"))+" "+
                      number(relation+1)+"/"+number(int(nodes[selected].parents.size()))+" - "+entries[p].name);
            }
            else
            {
                controls[Previous]->setVisible(false);
                controls[Next]->setVisible(false);
                controls[Jump]->setVisible(false);
            }
            for (int k=0;k<StateCount;++k)
            {
                static const int split[]={0,18,37,54,84,100};
                legend[k]->setCoord(w*split[k]/100,h-23,w*(split[k+1]-split[k])/100,23);
                legend[k]->setCaption(stateText(State(k)));
                legend[k]->setTextColour(colour(State(k)));
            }
        }

        void action(ManagementScreen* screen,Research* tech)
        {
            int k=pending;
            pending=-1;
            if (k<0) return;
            dirty=true;
            const int w=canvas->getWidth(), h=canvas->getHeight()-24;
            if (k>=Card)
            {
                if (k-Card<int(nodes.size())) { selected=k-Card; relation=0; }
            }
            else if (k>=Categories)
            {
                const int next=first+k-Categories;
                if (next>=int(categories.size())) return;
                category=next;
                selected=-1;
                fit=relayout=true;
            }
            else switch (k)
            {
            case Mode:
                list=!list;
                dragging=false;
                focused=-1;
                lineage.assign(nodes.size(),0);
                break;
            case Back: --first; break;
            case Forward: ++first; break;
            case Minus: case Plus: case Actual:
                camera.zoomAt(k==Actual ? 1. : camera.zoom*(k==Plus ? 1.15 : 1/1.15),w/2,h/2);
                break;
            case Fit: fit=true; break;
            case Icons: icons=!icons; fit=true; break;
            case Levels: levels=!levels; break;
            case Previous: case Next:
                if (parentIndex()>=0)
                {
                    const int count=int(nodes[selected].parents.size());
                    relation=(relation+count+(k==Next ? 1 : -1))%count;
                }
                break;
            case Jump:
                if (parentIndex()>=0)
                {
                    selected=parentIndex();
                    relation=0;
                    if (category && category!=nodes[selected].category)
                    {
                        category=first=nodes[selected].category;
                        arrange();
                    }
                    const auto pos=layout.pos[selected];
                    camera.x=w*.5-(pos.col*Camera::pitchX(icons)+(Camera::pitchX(icons)-48)*.5)*camera.zoom;
                    camera.y=h*.5-(pos.row*Camera::pitchY(icons)+(Camera::pitchY(icons)-10)*.5)*camera.zoom;
                    focused=-1;
                }
                break;
            case Add:
                if (selected>=0)
                {
                    GameData* d=data(selected);
                    if (!d || tech->isFinished(d) || tech->isInQueue(d) || tech->needsATechBench(d)>0) break;
                    // Identical sender contract to the native list. The game validates
                    // prerequisites, pays and updates its queue; no direct queue writes.
                    controls[Add]->setUserString("id",entries[selected].id);
                    screen->addButtonPress(controls[Add],0,0,MyGUI::MouseButton::Left);
                    entries[selected].checked=false;
                    focused=-1;
                }
                break;
            }
        }

        void edge(size_t& count,int x,int y,int right,int bottom,Colour c)
        {
            const int l=std::max(0,std::min(x,right)), t=std::max(24,std::min(y,bottom));
            const int r=std::min(canvas->getWidth(),std::max(x,right)+2);
            const int b=std::min(canvas->getHeight(),std::max(y,bottom)+2);
            if (l>=r || t>=b || count>=2048) return;
            if (count==segments.size()) segments.push_back(bar(wires));
            Widget* part=segments[count++];
            part->setCoord(l,t,r-l,b-t);
            part->setColour(c);
            part->setVisible(true);
        }

        void addTile()
        {
            Tile a;
            a.box=button(cards);
            bind(a.box);
            a.box->eventMouseButtonDoubleClick+=MyGUI::newDelegate(this,&Tree::doubleClick);
            a.line=bar(a.box);
            a.name=text(a.box);
            a.status=text(a.box);
            a.image=a.box->createWidget<MyGUI::ImageBox>("ImageBox",IntCoord(0,0,1,1),MyGUI::Align::Default);
            a.image->setNeedMouseFocus(false);
            tiles.push_back(a);
        }

        std::string unlock(GameData* d)
        {
            static const char* const fields[]={"enable item","enable armour","enable backpack","enable weapon type",
                "enable robotics","enable crossbow","enable buildings","improve buildings"};
            for (size_t j=0;j<_countof(fields);++j)
            {
                const auto refs=d->getReferenceListIfExists(fields[j]);
                if (!refs || refs->empty()) continue;
                GameData* item=ou->gamedata.getData((*refs)[0].sid);
                if (!item) continue;
                const auto file=item->filesdata.find("icon");
                if (file!=item->filesdata.end() && !file->second.empty())
                {
                    const std::string base=file->second.substr(file->second.find_last_of("/\\")+1);
                    if (!base.empty() && ResourceKnown(base)) return base;
                }
                if (item->type==BUILDING)
                {
                    if (!au || !au->render || !au->render->renderToTextureIconMachine) continue;
                    const std::string& id=item->stringID;
                    if (id.empty() || id.size()>=220 || id.find_first_of("\\/:*?\"<>|")!=std::string::npos ||
                        id.find('\0')!=std::string::npos) continue;
                    std::string texture;
                    au->render->renderToTextureIconMachine->renderBuilding(item,texture,iVector2(128,128),-90.f,30.f);
                    return texture;
                }
                else
                {
                    const std::string icon=ItemIconTexture(item);
                    if (!icon.empty()) return icon;
                }
            }
            return "";
        }

        State status(int i,Research* tech,DWORD now)
        {
            Entry& e=entries[i];
            if (e.checked && DWORD(now-e.checkedAt)<550) return e.cached;
            GameData* d=data(i);
            e.cached=state(tech,d);
            e.checked=true;
            e.checkedAt=now;
            e.status=stateText(e.cached);
            if (e.cached==Queued && d)
            {
                const float f=tech->getResearchProgress(d);
                if (f>0.f && f<=1.f) e.status+=" "+number(int(f*100))+"%";
            }
            return e.cached;
        }

        void updateStates(Research* tech)
        {
            const DWORD now=GetTickCount();
            State chosen=selected<0 ? Blocked : status(selected,tech,now);
            controls[Add]->setEnabled(chosen==Ready || chosen==Missing);
            for (size_t j=0;j<tiles.size() && tiles[j].index>=0;++j)
            {
                Tile& a=tiles[j];
                const int i=a.index;
                State s=status(i,tech,now);
                if (a.status->getVisible())
                {
                    a.status->setTextColour(colour(s));
                    const MyGUI::UString label(levels ? number(nodes[i].level)+" | "+entries[i].status : entries[i].status);
                    if (a.status->getCaption()!=label) a.status->setCaption(label);
                }
                else
                {
                    a.name->setTextColour(colour(s));
                    if (levels) a.name->setCaption(number(nodes[i].level)+" | "+entries[i].name);
                }
            }
            if (focused>=0 && help->getVisible())
            {
                status(focused,tech,now);
                help->setCaption(entries[focused].name+" - "+entries[focused].status);
            }
            refresh=now;
        }

        // Resolve only one visible unlock at a time. Newly exposed pages
        // never cause an entire category of native renders in a single frame.
        void loadPreview()
        {
            if (!icons || !iconWork || dragging || DWORD(GetTickCount()-lastIcon)<100) return;
            for (size_t j=0;j<tiles.size() && tiles[j].index>=0;++j)
            {
                Tile& a=tiles[j];
                Entry& e=entries[a.index];
                if (e.iconChecked) continue;
                e.iconChecked=true;
                lastIcon=GetTickCount();
                try
                {
                    GameData* d=data(a.index);
                    if (d) e.texture=unlock(d);
                    if (!e.texture.empty() && TextureSize(e.texture).width<=0) e.texture.clear();
                    if (!e.texture.empty()) showPreview(a,e);
                }
                catch (...)
                {
                    e.texture.clear();
                    ErrorLog("UITweaks: could not draw research preview for "+e.id);
                }
                return;
            }
            iconWork=false;
        }

        void showPreview(Tile& a,const Entry& e)
        {
            const int bw=a.box->getWidth(), bh=a.box->getHeight();
            int inset=10;
            const bool preview=icons && !e.texture.empty();
            a.image->setVisible(preview);
            if (preview)
            {
                a.image->setCoord(inset,5,bh-10,bh-10);
                if (a.image->getUserString("tex")!=e.texture)
                {
                    a.image->setImageTexture(e.texture);
                    a.image->setUserString("tex",e.texture);
                }
                inset+=bh-6;
            }
            const bool compact=bh<40;
            a.name->setCoord(inset,1,bw-inset-4,compact ? bh-2 : bh/2);
            a.status->setCoord(inset,bh/2,bw-inset-4,bh/2-2);
            a.status->setVisible(!compact);
        }

        void paint(Research* tech)
        {
            const int w=root.get()->getWidth(), h=root.get()->getHeight();
            const int width=w, height=h-108;
            canvas->setCoord(0,57,width,height);
            wires->setCoord(0,0,width,height);
            cards->setCoord(0,24,width,height-24);
            if (fit) camera.fit(layout.cols,layout.rows,width,height-24,icons);
            fit=false;
            camera.clamp(layout.cols,layout.rows,width,height-24,icons);
            strip(w,h);
            const double z=camera.zoom, dx=Camera::pitchX(icons)*z, dy=Camera::pitchY(icons)*z;
            const int bw=int(dx-48*z), bh=int(dy-10*z);
            size_t labels=0, lines=0, used=0;
            for (int col=0;col<layout.cols;++col)
            {
                const int x=int(camera.x+col*dx);
                if (x>=width || x+bw<=0) continue;
                if (labels==tiers.size()) tiers.push_back(text(canvas));
                TextBox* t=tiers[labels++];
                t->setCoord(x,0,bw,23);
                t->setCaption(std::string(Tr("Tier"))+" "+number(columnLevels[col]));
                t->setTextColour(Colour(.89f,.75f,.49f));
                t->setVisible(true);
            }
            for (int i=0;i<int(nodes.size());++i)
            {
                const auto pos=layout.pos[i];
                if (pos.col<0) continue;
                const int x=int(camera.x+dx*pos.col), y=int(24+camera.y+dy*pos.row);
                const int mid=y+bh/2;
                for (size_t j=0;j<nodes[i].parents.size();++j)
                {
                    const int p=nodes[i].parents[j];
                    const auto from=layout.pos[p];
                    if (from.col<0) continue;
                    const int left=int(camera.x+dx*from.col)+bw;
                    const int top=int(24+camera.y+dy*from.row)+bh/2;
                    const int corner=x-int(24*z);
                    const bool up=lineage[p]<0 && (i==focused || lineage[i]<0);
                    const bool down=lineage[i]>0 && (p==focused || lineage[p]>0);
                    const Colour c=up ? Colour(.97f,.72f,.30f) : down ? Colour(.38f,.76f,.86f) : Colour(.34f,.33f,.30f);
                    edge(lines,left,top,corner,top,c);
                    edge(lines,corner,top,corner,mid,c);
                    edge(lines,corner,mid,x,mid,c);
                }
                if (x>=width || x+bw<=0 || y>=height || y+bh<=24 || used>=512) continue;
                if (used==tiles.size()) addTile();
                Tile& a=tiles[used++];
                a.index=i;
                a.box->setCoord(x,y-24,bw,bh);
                a.box->setVisible(true);
                a.line->setCoord(3,3,i==focused ? 5 : 3,bh-6);
                a.line->setColour(i==focused || i==selected ? Colour(1,.83f,.40f) :
                    lineage[i]<0 ? Colour(.83f,.56f,.2f) : lineage[i]>0 ? Colour(.31f,.68f,.84f) : Colour(.33f,.32f,.30f));
                Entry& e=entries[i];
                if (icons && !e.iconChecked) iconWork=true;
                showPreview(a,e);
                a.name->setCaption(e.name);
                a.name->setTextColour(i==focused || i==selected ? Colour(1,.86f,.55f) : Colour(.87f,.86f,.82f));
            }
            for (;used<tiles.size();++used) { tiles[used].index=-1; tiles[used].box->setVisible(false); }
            for (;lines<segments.size();++lines) segments[lines]->setVisible(false);
            for (;labels<tiers.size();++labels) tiers[labels]->setVisible(false);
            dirty=false;
            updateStates(tech);
        }
        // Avoid BaseLayout::assignWidget creating fake controls on a custom skin.
        static Widget* child(Widget* parent,const std::string& suffix)
        {
            for (size_t i=0;i<parent->getChildCount();++i)
            {
                Widget* w=parent->getChildAt(i);
                const std::string& name=w->getName();
                if (name.size()>=suffix.size() && name.compare(name.size()-suffix.size(),suffix.size(),suffix)==0)
                    return w;
            }
            return NULL;
        }

        void tick()
        {
            if (failed || !g_enabled || !g_researchTree)
            {
                if (active) close();
                return;
            }
            ManagementScreen* screen=ManagementScreen::getSingleton();
            if (!screen || !screen->getVisible() ||
                screen->getCurrentTab()!=2 || !ou || !ou->player || !ou->player->technology)
            {
                if (active) close();
                return;
            }
            Research* tech=ou->player->technology;
            if (active && (owner!=tech || !root.get() || !types.get() || !blueprints.get() || !toggle.get())) close();
            if (!active)
            {
                Widget* tab=screen->getTab(2);
                if (!tab || !tab->getInheritedVisible()) return;
                Widget* type=child(tab,"ResearchTypeList");
                Widget* bp=NULL;
                for (size_t i=0;i<tab->getChildCount() && !bp;++i)
                    bp=child(tab->getChildAt(i),"BlueprintsAvailablePanel");
                if (!type || !bp || !bp->getParent())
                {
                    failed=true;
                    ErrorLog("UITweaks: unsupported research layout, using native list");
                    return;
                }
                types.set(type);
                blueprints.set(bp->getParent());
                heading.set(child(tab,"lbResearchTypes"));
                title.set(child(tab,"lbResearchBlueprints"));
                if (!root.get()) create(tab);
                if (!toggle.get()) toggle.set(button(tab));
                controls[Mode]=toggle.get()->castType<Button>();
                controls[Mode]->setVisible(false);
                owner=tech;
                active=true;
                dirty=true;
            }
            const auto bp=blueprints.get()->getCoord(), group=types.get()->getCoord();
            const int w=bp.left+bp.width-group.left, h=bp.height;
            if (w<480 || h<180 || bp.top<20)
            {
                if (root.get()->getVisible()) root.get()->setVisible(false);
                if (toggle.get()->getVisible()) toggle.get()->setVisible(false);
                native(false);
                pending=pressed=-1;
                return;
            }
            const bool modeChanged=pending==Mode;
            if (modeChanged) action(screen,tech);
            if (controls[Mode]->getWidth()!=group.width || !toggle.get()->getVisible() ||
                controls[Mode]->getTop()+controls[Mode]->getHeight()!=bp.top || modeChanged)
            {
                const int bh=std::min(30,bp.top);
                place(Mode,group.left,bp.top-bh,group.width,bh,list ? Tr("Tree") : Tr("List"));
            }
            if (list)
            {
                if (root.get()->getVisible()) root.get()->setVisible(false);
                native(false);
                dirty=false;
                return;
            }
            const IntCoord rect(group.left,bp.top,w,h);
            if (root.get()->getCoord()!=rect)
            {
                root.get()->setCoord(rect);
                fit=dirty=true;
            }
            if (rebuild) snapshot();
            if (entries.empty()) { close(); failed=true; ErrorLog("UITweaks: no technologies found"); return; }
            if (pending>=0) action(screen,tech);
            if (relayout) arrange();
            if (!root.get()->getVisible()) root.get()->setVisible(true);
            native(true);
            auto input=MyGUI::InputManager::getInstancePtr();
            if (!input) return;
            if (!input->isCaptureMouse()) dragging=false;
            Widget* mouse=input->getMouseFocusWidget();
            // The pool still represents the old layout until paint finishes.
            int focus=dragging ? focused : (mouse && !dirty ? hit(mouse) : -1);
            if (focus<0) focus=selected;
            if (focused!=focus)
            {
                focused=focus;
                lineage=ResearchGraph::relatives(nodes,focused);
                if (focused>=0 && focused<int(entries.size()))
                {
                    controls[Jump]->setUserString("id",entries[focused].id);
                    screen->mouseOverCallback(controls[Jump],0,0);
                }
                dirty=true;
            }
            if (dirty) paint(tech);
            else if (DWORD(GetTickCount()-refresh)>=600)
            {
                updateStates(tech);
            }
            loadPreview();
        }
    };

    // Lifetime matches MyGUI's unlinker registry, like the other WidgetRefs.
    Tree& instance() { static Tree* const tree=new Tree(); return *tree; }
    void update()
    {
        try { instance().tick(); }
        catch (...) { instance().failed=true; instance().close(); ErrorLog("UITweaks: research tree failed, using the list"); }
    }
    void safeTick()
    {
        __try { update(); }
        __except(EXCEPTION_EXECUTE_HANDLER)
        {
            if (!instance().failed) ErrorLog("UITweaks: research tree unavailable, falling back to the list");
            instance().failed=true;
        }
    }
}
