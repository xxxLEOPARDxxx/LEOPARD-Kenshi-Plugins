#pragma once
// Single translation unit. Keep the native reorderable queue and desk warning.
// All other research panes are owned by this view and hidden when the tab closes.
namespace ResearchTree
{
    using MyGUI::Widget;
    using MyGUI::Button;
    using MyGUI::TextBox;
    using MyGUI::IntCoord;
    using MyGUI::Colour;
    using ResearchView::Camera;
    enum State { Ready, Done, Queued, Missing, Blocked, StateCount };
    enum Command { TreeMode, ListMode, Back, Forward, Minus, Fit, Plus, Actual, Icons, Levels,
                   Add, Jump, Categories, Card = Categories+12 };
    const char* const unlockKeys[]={"enable buildings","enable item","enable armour","enable backpack",
        "enable weapon type","enable weapon model","enable crossbow","enable robotics","improve buildings"};
    struct DetailRow
    {
        TextBox* label;
        MyGUI::ImageBox* image;
        Button* link;
        int target;
        std::string icon;
        bool attempted;
        std::string source;
        int width, height;
    };
    struct ListLine
    {
        int index, level, top;
        ListLine(int i,int l,int t) : index(i),level(l),top(t) {}
    };
    struct Entry
    {
        std::string id, name, texture;
        bool iconChecked, checked;
        State cached;
        DWORD checkedAt;
        std::string status, summary, previewId;
        bool summarized;
        Entry(GameData* d) : id(d->stringID), name(d->name), iconChecked(false), checked(false), cached(Blocked), checkedAt(0), summarized(false) {}
    };
    struct Tile
    {
        Button* box;
        Widget* line;
        TextBox *name, *status;
        MyGUI::ImageBox* image;
        int index, displayed, flags, textWidth, textHeight;
        State lastState;
        std::string lastStatus;
        Tile() : box(NULL), line(NULL), name(NULL), status(NULL), image(NULL), index(-1), displayed(-1), flags(-1), textWidth(0), textHeight(0), lastState(Blocked) {}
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
        case Missing: return Tr("Unavailable");
        default: return Tr("Locked");
        }
    }

    Colour colour(State s)
    {
        switch (s)
        {
        case Ready: return Colour(.97f,.94f,.84f);
        case Done: return Colour(.54f,.80f,.52f);
        case Queued: return Colour(.96f,.82f,.62f);
        case Missing: return Colour(.99f,.49f,.42f);
        default: return Colour(.64f,.63f,.60f);
        }
    }

    State state(Research* tech, GameData* d)
    {
        if (!d) return Blocked;
        if (tech->isFinished(d)) return Done;
        if (tech->isInQueue(d)) return Queued;
        if (!tech->checkRequirements(d,true,false)) return Blocked;
        if (tech->needsATechBench(d)>0) return Missing;
        return tech->hasPaidFor(d) || tech->canPayCosts(d) ? Ready : Missing;
    }

    struct Tree
    {
        WidgetRef root, toolbar, detail;
        WidgetRef retired[6], moved[4]; // native frames and queue controls
        IntCoord oldRect[4];
        bool savedVisible[6], hidden, active, failed, list, icons, levels;
        bool dirty, relayout, fit, rebuild;
        int category, first, selected, focused, pending, pressed, clicked;
        int jumpTarget, detailIndex, listOffset, listChoice, contentHeight;
        int pageWidth, pageHeight, detailWidth;
        bool updating, detailDirty;
        ResearchView::Pan pan;
        MyGUI::ScrollView* scroll;
        MyGUI::ListBox* groups;
        MyGUI::ScrollBar* scrollbar;
        TextBox* measure;
        Widget* swatch[StateCount];
        std::vector<DetailRow> rows;
        std::vector<ListLine> linesByLevel;
        std::map<std::string,int> ids;
        size_t usedRows, fixedRows;
        int fixedBottom;
        DWORD refresh, lastIcon;
        bool iconWork, detailWork;
        int imageTop, pinnedOffset;
        DWORD detailRefresh;
        Research* owner; // identity only, never dereferenced
        Widget *canvas, *wires, *cards, *viewport, *plane, *tierLayer;
        ResearchView::Region region;
        bool translated;
        size_t usedTiles, usedSegments, usedTiers;
        ResearchGraph::Relations relations;
        Button* controls[Card];
        TextBox* legend[StateCount];
        TextBox* caption;
        std::vector<TextBox*> tiers;
        std::vector<Widget*> segments;
        std::vector<Tile> tiles;
        std::vector<ResearchGraph::Node> nodes;
        std::vector<Entry> entries;
        std::vector<std::string> categories;
        std::vector<int> lineage, columnLevels;
        ResearchGraph::Layout layout;
        Camera camera;

        Tree() : hidden(false), active(false), failed(false), list(false), icons(true), levels(false),
            dirty(true), relayout(true), fit(true), rebuild(true), category(0), first(0),
            selected(-1), focused(-1), pending(-1), pressed(-1), clicked(-1), jumpTarget(-1), detailIndex(-1),
            listOffset(0), listChoice(-1), contentHeight(0), pageWidth(0), pageHeight(0), detailWidth(0),
            updating(false), detailDirty(true), scroll(NULL), groups(NULL), scrollbar(NULL), measure(NULL),
            usedRows(0), fixedRows(0), fixedBottom(0), refresh(0), lastIcon(0), iconWork(false), detailWork(false), imageTop(-1), pinnedOffset(0), detailRefresh(0), owner(NULL), canvas(NULL), wires(NULL), cards(NULL), viewport(NULL), plane(NULL), tierLayer(NULL), translated(false), usedTiles(0), usedSegments(0), usedTiers(0) {}

        void native(bool hide)
        {
            if (hidden==hide) return;
            if (hide)
                for (int j=0;j<4;++j)
                    if (moved[j].get()) oldRect[j]=moved[j].get()->getCoord();
            for (int i=0;i<6;++i)
            {
                Widget* w=retired[i].get();
                if (!w) continue;
                if (hide) savedVisible[i]=w->getVisible();
                w->setVisible(hide ? false : savedVisible[i]);
            }
            if (!hide)
                for (int j=0;j<4;++j)
                    if (moved[j].get()) moved[j].get()->setCoord(oldRect[j]);
            hidden=hide;
        }

        void close()
        {
            if (root.get()) root.get()->setVisible(false);
            if (toolbar.get()) toolbar.get()->setVisible(false);
            if (detail.get()) detail.get()->setVisible(false);
            native(false);
            active=false;
            pan.end();
            translated=false;
            pending=pressed=clicked=listChoice=-1;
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
            ids.clear();
            textures.clear();
            for (size_t r=0;r<usedRows;++r)
            {
                rows[r].icon.clear();
                rows[r].attempted=false;
                if (rows[r].image) rows[r].image->setVisible(false);
            }
            std::map<std::string,int> groupIds;
            for (uint32_t n=0;n<records.size();++n)
            {
                GameData* d=records[n];
                if (!d || d->stringID.empty() || d->name.empty()) continue;
                const auto bp=d->bdata.find("blueprint only");
                if (bp!=d->bdata.end() && bp->second) continue;
                const auto removed=d->bdata.find("REMOVED");
                if (removed!=d->bdata.end() && removed->second) continue;
                if (!ids.insert(std::make_pair(d->stringID,0)).second) continue;
                groupIds[groupName(d)]=0;
                entries.push_back(Entry(d));
            }
            records.clear();
            std::sort(entries.begin(),entries.end(),byName);
            nodes.resize(entries.size());
            for (int i=0;i<int(entries.size());++i) ids[entries[i].id]=i;
            category=0;
            for (auto g=groupIds.begin();g!=groupIds.end();++g)
            {
                g->second=int(categories.size());
                categories.push_back(g->first);
                if (g->first==previous || (initial && (_stricmp(g->first.c_str(),"Core")==0 ||
                    g->first==Tr("Core")))) category=g->second;
            }
            for (int i=0;i<int(nodes.size());++i)
            {
                GameData* d=data(i);
                nodes[i].level=nodes[i].category=0;
                if (!d) continue;
                const auto lv=d->idata.find("level");
                nodes[i].level=lv!=d->idata.end() ? lv->second : 0;
                nodes[i].category=groupIds[groupName(d)];
                const auto refs=d->getReferenceListIfExists("requirements");
                if (!refs) continue;
                for (size_t j=0;j<refs->size();++j)
                {
                    if ((*refs)[j].values.value[0]==INT_MAX) continue;
                    const auto parent=ids.find((*refs)[j].sid);
                    if (parent!=ids.end() && parent->second!=i) nodes[i].parents.push_back(parent->second);
                }
            }
            relations.build(nodes);
            if (g_debug) DebugLog("UITweaks: research tree, technologies = "+number(int(entries.size())));
            for (size_t j=0;j<tiles.size();++j) tiles[j].displayed=tiles[j].index=-1;
            pressed=selected=focused=-1;
            pending=-1;
            first=category<ResearchView::Strip(pageWidth-584).page ? 0 : category;
            listOffset=0;
            detailIndex=jumpTarget=-1;
            pinnedOffset=0;
            detailDirty=true;
            updating=true;
            groups->removeAllItems();
            for (size_t j=0;j<categories.size();++j) groups->addItem(categories[j]);
            groups->setIndexSelected(category);
            updating=false;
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
            // A second view of the same filtered indices, grouped by the real
            // tech level. A list header consumes a separate row.
            linesByLevel.clear();
            std::map<int,std::vector<int> > byTier;
            for (int i=0;i<int(nodes.size());++i)
                if (shown[i]) byTier[nodes[i].level].push_back(i);
            contentHeight=0;
            for (auto it=byTier.begin();it!=byTier.end();++it)
            {
                linesByLevel.push_back(ListLine(-1,it->first,contentHeight));
                contentHeight+=28;
                for (size_t j=0;j<it->second.size();++j)
                {
                    linesByLevel.push_back(ListLine(it->second[j],it->first,contentHeight));
                    contentHeight+=listPitch();
                }
            }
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

        int listPitch() const { return icons ? 72 : 54; }
        void press(Widget* sender,int x,int y,MyGUI::MouseButton key)
        {
            if (!active || key!=MyGUI::MouseButton::Left) return;
            pressed=hit(sender);
            if (pressed<0) clicked=-1;
            pan.begin(x,y);
        }
        void release(Widget*,int x,int y,MyGUI::MouseButton key)
        {
            if (key==MyGUI::MouseButton::Left) { motion(x,y); pan.end(); }
        }
        void slide(int delta)
        {
            const int limit=std::max(0,contentHeight-canvas->getHeight());
            listOffset=std::max(0,std::min(limit,listOffset+delta));
            dirty=true;
        }
        void motion(int x,int y)
        {
            if (!pan.move(x,y)) return;
            pressed=clicked=-1;
            if (list) slide(-pan.dy);
            else { camera.x+=pan.dx; camera.y+=pan.dy; translated=true; }
        }
        void drag(Widget*,int x,int y,MyGUI::MouseButton key)
        {
            if (key==MyGUI::MouseButton::Left) motion(x,y);
        }
        void onScroll(MyGUI::ScrollBar*,size_t pos)
        {
            if (!updating && list && active) { listOffset=int(pos); dirty=true; }
        }
        void onGroup(MyGUI::ListBox*,size_t pos)
        {
            if (!updating && list && active && pos<categories.size()) listChoice=int(pos);
        }
        void wheel(Widget*,int delta)
        {
            if (!delta || !root.get() || !active) return;
            if (list) { slide(delta>0 ? -listPitch() : listPitch()); return; }
            const auto mouse=MyGUI::InputManager::getInstance().getMousePosition();
            const auto origin=canvas->getAbsolutePosition();
            camera.zoomAt(camera.zoom*(delta>0 ? 1.15 : 1/1.15),mouse.left-origin.left,mouse.top-origin.top-24,icons);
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
            for (size_t k=0;k<usedTiles;++k)
                if (w==tiles[k].box && tiles[k].index<int(entries.size())) return tiles[k].index;
            return -1;
        }
        void click(Widget* w)
        {
            if (!active || !root.get()) return;
            for (int k=0;k<Card;++k)
                if (controls[k]==w) { clicked=-1; pending=k; return; }
            for (size_t j=0;j<usedRows;++j)
                if (rows[j].link==w && rows[j].target>=0)
                { jumpTarget=rows[j].target; pending=Jump; return; }
            int i=hit(w);
            clicked=i>=0 && pressed==i && pan.canClick() ? i : -1;
            if (clicked>=0) pending=Card+clicked;
        }
        void doubleClick(Widget* w)
        {
            if (!active || !root.get()) return;
            const int i=hit(w);
            if (i>=0 && i==pressed && i==clicked && i==selected && pan.canClick()) pending=Add;
            clicked=-1;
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
            WidgetRef* owned[]={&root,&toolbar,&detail};
            for (int i=0;i<3;++i)
                if (owned[i]->get()) MyGUI::Gui::getInstance().destroyWidget(owned[i]->get());
            rows.clear();
            usedRows=0;
            tiles.clear();
            tiers.clear();
            segments.clear();
            usedTiles=usedSegments=usedTiers=0;
            Widget* panel=tab->createWidget<Widget>("WhiteSkin",IntCoord(0,0,1,1),MyGUI::Align::Default);
            root.set(panel);
            panel->setVisible(false);
            panel->setColour(Colour(.105f,.105f,.105f));
            canvas=panel->createWidget<Widget>("WhiteSkin",IntCoord(0,0,1,1),MyGUI::Align::Default);
            canvas->setColour(Colour(.075f,.075f,.075f));
            bind(canvas);
            viewport=canvas->createWidget<Widget>("PanelEmpty",IntCoord(0,0,1,1),MyGUI::Align::Default);
            plane=viewport->createWidget<Widget>("PanelEmpty",IntCoord(0,0,1,1),MyGUI::Align::Default);
            bind(viewport);
            bind(plane);
            wires=plane->createWidget<Widget>("PanelEmpty",IntCoord(0,0,1,1),MyGUI::Align::Default);
            wires->setNeedMouseFocus(false);
            cards=plane->createWidget<Widget>("PanelEmpty",IntCoord(0,0,1,1),MyGUI::Align::Default);
            bind(cards);
            tierLayer=canvas->createWidget<Widget>("PanelEmpty",IntCoord(0,0,1,1),MyGUI::Align::Default);
            tierLayer->setNeedMouseFocus(false);
            groups=panel->createWidget<MyGUI::ListBox>("Kenshi_ListBoxEmpty",IntCoord(0,0,180,200),MyGUI::Align::Default);
            groups->eventListChangePosition+=MyGUI::newDelegate(this,&Tree::onGroup);
            scrollbar=panel->createWidget<MyGUI::ScrollBar>("Kenshi_ScrollBarV",IntCoord(0,0,24,200),MyGUI::Align::Default);
            scrollbar->eventScrollChangePosition+=MyGUI::newDelegate(this,&Tree::onScroll);
            for (int k=0;k<StateCount;++k) { legend[k]=text(panel); swatch[k]=bar(panel); }
            toolbar.set(tab->createWidget<Widget>("PanelEmpty",IntCoord(0,0,1,1),MyGUI::Align::Default));
            toolbar.get()->setVisible(false);
            caption=text(toolbar.get());
            detail.set(tab->createWidget<Widget>("PanelEmpty",IntCoord(0,0,1,1),MyGUI::Align::Default));
            detail.get()->setVisible(false);
            scroll=detail.get()->createWidget<MyGUI::ScrollView>("Kenshi_ScrollView",IntCoord(0,0,260,150),MyGUI::Align::Default);
            scroll->setVisibleHScroll(false);
            scroll->setCanvasAlign(MyGUI::Align::Left|MyGUI::Align::Top);
            measure=text(detail.get());
            measure->setVisible(false);
            for (int k=0;k<Card;++k)
                controls[k]=k==Jump ? NULL : button(k==Add ? detail.get() : toolbar.get());
            rebuild=true;
        }
        void place(int k,int x,int y,int w,int h,const std::string& caption,bool lit=false)
        {
            Button* b=controls[k];
            b->setCoord(x,y,w,h);
            b->setCaption(caption);
            b->setStateSelected(lit);
            b->setTextAlign(MyGUI::Align::Center);
            b->setTextColour(lit ? Colour(1.f,.82f,.40f) : Colour(.82f,.81f,.77f));
            b->setVisible(true);
        }

        void strip(int w,int h)
        {
            const int r=pageWidth-584;
            const ResearchView::Strip rail(r);
            first=std::max(0,std::min(first,int(categories.size())-rail.page));
            for (int k=Back;k<=Actual;++k) controls[k]->setVisible(!list);
            caption->setVisible(list);
            if (list)
            {
                caption->setCoord(0,0,r+234,34);
                caption->setCaption(categories[category]);
            }
            else
            {
                place(Back,0,0,rail.arrow,34,"<");
                place(Forward,r-rail.arrow,0,rail.arrow,34,">");
                place(Minus,r,0,32,34,"-");
                place(Fit,r+32,0,108,34,Tr("Fit"));
                place(Plus,r+140,0,32,34,"+");
                place(Actual,r+172,0,62,34,number(int(camera.zoom*100+.5))+"%");
            }
            for (int k=0;k<12;++k)
            {
                if (!list && k<rail.page && first+k<int(categories.size()))
                    place(Categories+k,rail.arrow+k*rail.slot,0,rail.slot,34,categories[first+k],category==first+k);
                else controls[Categories+k]->setVisible(false);
            }
            if (list) controls[Levels]->setVisible(false);
            else place(Levels,r+234,0,82,34,Tr("Levels"),levels);
            place(Icons,r+316,0,108,34,Tr("Thumbnails"),icons);
            place(TreeMode,r+424,0,80,34,Tr("Tree"),!list);
            place(ListMode,r+504,0,80,34,Tr("List"),list);
            for (int k=0;k<StateCount;++k)
            {
                static const int split[]={0,19,41,60,82,100};
                const int x=w*split[k]/100;
                swatch[k]->setCoord(x+4,h-17,9,9);
                swatch[k]->setColour(colour(State(k)));
                legend[k]->setCoord(x+15,h-26,w*split[k+1]/100-x-15,26);
                legend[k]->setCaption(stateText(State(k)));
                legend[k]->setTextColour(colour(State(k)));
            }
        }

        void choose(int next)
        {
            if (next<0 || next>=int(categories.size())) return;
            category=next;
            selected=clicked=-1;
            pinnedOffset=listOffset=0;
            updating=true;
            groups->setIndexSelected(category);
            updating=false;
            const ResearchView::Strip rail(pageWidth-584);
            if (category<first || category>=first+rail.page) first=category;
            fit=relayout=dirty=detailDirty=true;
        }

        void action(ManagementScreen* screen,Research* tech)
        {
            const int k=pending;
            pending=-1;
            if (listChoice>=0) { choose(listChoice); listChoice=-1; }
            if (k<0) return;
            dirty=true;
            const int w=canvas->getWidth(), h=canvas->getHeight()-24;
            if (k>=Card)
            {
                if (k-Card<int(nodes.size()))
                {
                    if (selected!=k-Card) pinnedOffset=0;
                    selected=k-Card;
                    detailDirty=true;
                }
            }
            else if (k>=Categories) choose(first+k-Categories);
            else switch (k)
            {
            case TreeMode: case ListMode:
                list=k==ListMode;
                pan.end();
                if (list) groups->beginToItemSelected();
                jumpTarget=selected;
                break;
            case Back: --first; break;
            case Forward: ++first; break;
            case Minus: case Plus: case Actual:
                camera.zoomAt(k==Actual ? 1. : camera.zoom*(k==Plus ? 1.15 : 1/1.15),w/2,h/2,icons);
                break;
            case Fit: fit=true; break;
            case Icons:
                icons=!icons;
                fit=relayout=detailDirty=true;
                jumpTarget=selected;
                break;
            case Levels: levels=!levels; break;
            case Jump:
                if (jumpTarget>=0 && jumpTarget<int(nodes.size()))
                {
                    if (category && category!=nodes[jumpTarget].category) choose(nodes[jumpTarget].category);
                    selected=jumpTarget;
                    pinnedOffset=0;
                    detailDirty=true;
                }
                break;
            case Add:
                if (selected>=0)
                {
                    GameData* d=data(selected);
                    if (!d || state(tech,d)!=Ready) break;
                    // Identical sender contract to the native list. The game validates
                    // prerequisites, pays and updates its queue; no direct queue writes.
                    controls[Add]->setUserString("id",entries[selected].id);
                    screen->addButtonPress(controls[Add],0,0,MyGUI::MouseButton::Left);
                    for (size_t j=0;j<entries.size();++j) entries[j].checked=false;
                    detailDirty=true;
                    focused=-1;
                }
                break;
            }
        }

        void edge(size_t& count,int x,int y,int right,int bottom,Colour c)
        {
            const int l=std::max(0,std::min(x,right)), t=std::max(0,std::min(y,bottom));
            const int r=std::min(wires->getWidth(),std::max(x,right)+2);
            const int b=std::min(wires->getHeight(),std::max(y,bottom)+2);
            if (l>=r || t>=b) return;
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

        void summarize(int i)
        {
            Entry& e=entries[i];
            if (e.summarized) return;
            e.summarized=true;
            GameData* d=data(i);
            if (!d) return;
            int n=0;
            for (size_t j=0;j<_countof(unlockKeys);++j)
            {
                const auto refs=d->getReferenceListIfExists(unlockKeys[j]);
                if (!refs) continue;
                for (size_t k=0;k<refs->size();++k)
                {
                    if ((*refs)[k].values.value[0]==INT_MAX) continue;
                    if (!n)
                    {
                        GameData* item=ou->gamedata.getData((*refs)[k].sid);
                        if (!item) continue;
                        e.summary=item->name;
                        e.previewId=item->stringID;
                    }
                    ++n;
                }
            }
            if (n>1) e.summary+=" +"+number(n-1);
        }

        std::map<std::string,std::string> textures;
        std::string previewTexture(GameData* item)
        {
            const auto file=item->filesdata.find("icon");
            if (file!=item->filesdata.end() && !file->second.empty())
            {
                const std::string base=file->second.substr(file->second.find_last_of("/\\")+1);
                if (!base.empty() && ResourceKnown(base)) return base;
            }
            if (item->type==BUILDING)
            {
                if (!au || !au->render || !au->render->renderToTextureIconMachine) return "";
                const std::string& id=item->stringID;
                if (id.empty() || id.size()>=220 || id.find_first_of("\\/:*?\"<>|")!=std::string::npos ||
                    id.find('\0')!=std::string::npos) return "";
                std::string texture;
                au->render->renderToTextureIconMachine->renderBuilding(item,texture,iVector2(128,128),-90.f,30.f);
                return texture;
            }
            else
            {
                const std::string icon=ItemIconTexture(item);
                if (!icon.empty()) return icon;
            }
            return "";
        }

        std::string lookupTexture(const std::string& id)
        {
            if (id.empty()) return "";
            const auto it=textures.find(id);
            if (it!=textures.end()) return it->second;
            std::string texture;
            try
            {
                GameData* item=ou->gamedata.getData(id);
                if (item) texture=previewTexture(item);
                if (!texture.empty() && TextureSize(texture).width<=0) texture.clear();
            }
            catch (...) { ErrorLog("UITweaks: could not draw research preview for "+id); }
            textures[id]=texture;
            return texture;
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

#include "ResearchDetails.h"

        MyGUI::UString fitted(const std::string& value,int pixels,int limit,int& count)
        {
            MyGUI::UString label(value);
            count=1;
            measure->setCaption(label);
            if (measure->getTextSize().width<=pixels) return label;
            if (limit>1)
            {
                label=wrap(value,pixels,count);
                if (count<=limit) return label;
            }
            // Only extremely long labels need shortening. Keep their beginning,
            // including the optional tier, and show the full name in the details.
            count=limit;
            const size_t split=limit==1 ? 0 : label.find('\n')+1;
            const MyGUI::UString prefix=label.substr(0,split);
            size_t lo=0, hi=std::min<size_t>(label.length()-split,256);
            const size_t end=label.find('\n',split);
            if (end!=MyGUI::UString::npos) hi=std::min(hi,end-split);
            const MyGUI::UString dots("...");
            while (lo<hi)
            {
                const size_t n=(lo+hi+1)/2;
                measure->setCaption(label.substr(split,n)+dots);
                if (measure->getTextSize().width<=pixels) lo=n;
                else hi=n-1;
            }
            return prefix+label.substr(split,lo)+dots;
        }

        void updateStates(Research* tech)
        {
            const DWORD now=GetTickCount();
            for (size_t j=0;j<tiles.size() && tiles[j].index>=0;++j)
            {
                Tile& a=tiles[j];
                const int i=a.index;
                State s=status(i,tech,now);
                const Entry& e=entries[i];
                const int flags=(list ? 1 : 0)|(levels ? 2 : 0)|(i==selected || i==focused ? 8 : 0);
                const int width=a.name->getWidth(), height=a.box->getHeight();
                if (a.displayed!=i || (a.flags&3)!=(flags&3) || a.textWidth!=width ||
                    a.textHeight!=height || a.lastStatus!=e.status)
                {
                    const std::string prefix=levels && !list ? number(nodes[i].level)+" | " : "";
                    const int pixels=std::max(20,width-10);
                    int lines=1;
                    const MyGUI::UString name=list ? MyGUI::UString(e.name) : fitted(prefix+e.name,pixels,2,lines);
                    if (a.name->getCaption()!=name) a.name->setCaption(name);
                    const bool secondary=list || height>=lines*21+28;
                    const int top=secondary ? (lines==1 ? height/2 : height*2/3) : height-2;
                    a.name->setCoord(a.name->getLeft(),1,width,top);
                    a.status->setVisible(secondary);
                    if (secondary)
                    {
                        const std::string summary=e.summary.empty() || (s==Queued && !list) ? e.status :
                            list ? e.status+"  |  "+e.summary : e.summary;
                        const int summaryLines=height-top>=46 ? 2 : 1;
                        const MyGUI::UString label=list ? MyGUI::UString(summary) : fitted(summary,pixels,summaryLines,lines);
                        a.status->setCoord(a.name->getLeft(),top,width,height-top-2);
                        if (a.status->getCaption()!=label) a.status->setCaption(label);
                    }
                    a.textWidth=width; a.textHeight=height;
                }
                else if (a.flags==flags && a.lastState==s) continue;
                a.displayed=i;
                a.flags=flags;
                a.lastState=s;
                a.lastStatus=e.status;
                a.name->setTextColour(i==selected || i==focused ? Colour(1,.86f,.55f) : colour(s));
                a.status->setTextColour(colour(s));
            }
            refresh=now;
        }

        void loadPreview()
        {
            if (!icons || pan.down || DWORD(GetTickCount()-lastIcon)<100) return;
            const int top=-scroll->getViewOffset().top;
            if (detailWork || top!=imageTop)
            {
                imageTop=top;
                for (size_t j=0;j<usedRows;++j)
                {
                    DetailRow& r=rows[j];
                    if (r.attempted || r.icon.empty() || r.image->getTop()+28<top ||
                        r.image->getTop()>=top+scroll->getHeight()) continue;
                    r.attempted=true;
                    lastIcon=GetTickCount();
                    const std::string texture=lookupTexture(r.icon);
                    if (!texture.empty()) { r.image->setImageTexture(texture); r.image->setVisible(true); }
                    detailWork=true;
                    return;
                }
                detailWork=false;
            }
            if (!iconWork) return;
            for (size_t j=0;j<tiles.size() && tiles[j].index>=0;++j)
            {
                Tile& a=tiles[j];
                Entry& e=entries[a.index];
                if (e.iconChecked || e.previewId.empty()) continue;
                const int x=plane->getLeft()+a.box->getLeft(), y=plane->getTop()+a.box->getTop();
                if (x>=viewport->getWidth() || x+a.box->getWidth()<=0 ||
                    y>=viewport->getHeight() || y+a.box->getHeight()<=0) continue;
                e.iconChecked=true;
                lastIcon=GetTickCount();
                e.texture=lookupTexture(e.previewId);
                if (!e.texture.empty()) showPreview(a,e);
                return;
            }
            iconWork=false;
        }

        void showPreview(Tile& a,const Entry& e)
        {
            const int bw=a.box->getWidth(), bh=a.box->getHeight();
            int inset=10;
            const bool reserved=icons && !e.previewId.empty() && bw>bh+72;
            const bool preview=reserved && !e.texture.empty();
            a.image->setVisible(preview);
            if (preview)
            {
                a.image->setCoord(inset,5,bh-10,bh-10);
                if (a.image->getUserString("tex")!=e.texture)
                {
                    a.image->setImageTexture(e.texture);
                    a.image->setUserString("tex",e.texture);
                }
            }
            // Loading a thumbnail must not cause another text layout pass.
            if (reserved) inset+=bh-6;
            if (a.name->getLeft()!=inset || a.name->getWidth()!=bw-inset-4)
            {
                a.name->setCoord(inset,1,bw-inset-4,bh-2);
                a.textWidth=0;
            }
        }

        void drawTile(size_t& used,int i,int x,int y,int bw,int bh)
        {
            if (used==tiles.size()) addTile();
            Tile& a=tiles[used++];
            a.index=i;
            a.box->setCoord(x,y,bw,bh);
            a.box->setVisible(true);
            a.line->setCoord(3,3,i==focused ? 5 : 3,bh-6);
            a.line->setColour(i==focused || i==selected ? Colour(1,.83f,.40f) :
                lineage[i]<0 ? Colour(.83f,.56f,.2f) : lineage[i]>0 ? Colour(.31f,.68f,.84f) : Colour(.33f,.32f,.30f));
            summarize(i);
            Entry& e=entries[i];
            if (icons && !e.iconChecked && !e.previewId.empty())
            {
                const auto known=textures.find(e.previewId);
                if (known!=textures.end()) { e.texture=known->second; e.iconChecked=true; }
                else iconWork=true;
            }
            showPreview(a,e);
        }

        void paint(Research* tech)
        {
            const int w=root.get()->getWidth(), h=root.get()->getHeight();
            const int left=list ? std::max(142,w*24/100) : 0;
            const int width=w-left-(list ? 26 : 0), height=h-27;
            canvas->setCoord(left,0,width,height);
            wires->setVisible(!list);
            const int padX=list ? 0 : ResearchView::Region::PadX;
            const int padY=list ? 0 : ResearchView::Region::PadY;
            const int top=list ? 0 : 24;
            viewport->setCoord(0,top,width,height-top);
            plane->setCoord(-padX,-padY,width+2*padX,height-top+2*padY);
            wires->setCoord(0,0,plane->getWidth(),plane->getHeight());
            cards->setCoord(0,0,plane->getWidth(),plane->getHeight());
            tierLayer->setCoord(-padX,0,plane->getWidth(),list ? height : top);
            groups->setVisible(list);
            scrollbar->setVisible(list);
            if (!list && fit)
            {
                camera.fit(layout.cols,layout.rows,width,height-24,icons);
                fit=false;
            }
            if (jumpTarget>=0 && jumpTarget<int(nodes.size()))
            {
                if (list)
                {
                    for (size_t j=0;j<linesByLevel.size();++j)
                        if (linesByLevel[j].index==jumpTarget) listOffset=linesByLevel[j].top-height/2+listPitch()/2;
                }
                else
                {
                    const auto pos=layout.pos[jumpTarget];
                    const ResearchView::Grid g(camera.zoom,icons);
                    camera.x=width*.5-(pos.col*g.dx+g.bw*.5);
                    camera.y=(height-24)*.5-(pos.row*g.dy+g.bh*.5);
                }
                jumpTarget=-1;
            }
            if (!list) camera.clamp(layout.cols,layout.rows,width,height-24,icons);
            strip(w,h);
            size_t labels=0, lines=0, used=0;
            if (list)
            {
                groups->setCoord(0,0,left-6,height);
                scrollbar->setCoord(w-24,0,24,height);
                const int limit=std::max(0,contentHeight-height);
                listOffset=std::max(0,std::min(limit,listOffset));
                updating=true;
                scrollbar->setScrollRange(limit+1);
                scrollbar->setScrollPosition(listOffset);
                scrollbar->setScrollPage(listPitch());
                scrollbar->setScrollWheelPage(listPitch());
                scrollbar->setScrollViewPage(height);
                scrollbar->setTrackSize(std::max(18,(height-52)*height/std::max(height,contentHeight)));
                scrollbar->setVisible(limit>0);
                updating=false;
                for (size_t j=0;j<linesByLevel.size();++j)
                {
                    const ListLine& item=linesByLevel[j];
                    const int y=item.top-listOffset;
                    if (y>=height) break;
                    if (y+listPitch()<=0) continue;
                    if (item.index>=0) drawTile(used,item.index,2,y,width-4,listPitch()-4);
                    else
                    {
                        if (labels==tiers.size()) tiers.push_back(text(tierLayer));
                        TextBox* t=tiers[labels++];
                        t->setCoord(2,y,width-4,26);
                        t->setCaption(std::string(Tr("Tier"))+" "+number(item.level));
                        t->setTextColour(Colour(.89f,.75f,.49f));
                        t->setVisible(true);
                    }
                }
            }
            else
            {
                region.reset(int(camera.x),int(camera.y));
                graph(plane->getWidth(),plane->getHeight(),labels,lines,used);
            }
            for (size_t j=used;j<usedTiles;++j) { tiles[j].index=-1; tiles[j].box->setVisible(false); }
            for (size_t j=lines;j<usedSegments;++j) segments[j]->setVisible(false);
            for (size_t j=labels;j<usedTiers;++j) tiers[j]->setVisible(false);
            usedTiles=used; usedSegments=lines; usedTiers=labels;
            dirty=false;
            updateStates(tech);
        }

        void graph(int width,int height,size_t& labels,size_t& lines,size_t& used)
        {
            const ResearchView::Grid g(camera.zoom,icons);
            const int originX=region.x+ResearchView::Region::PadX;
            const int originY=region.y+ResearchView::Region::PadY;
            const int bw=g.bw,bh=g.bh;
            for (int col=0;col<layout.cols;++col)
            {
                const int x=originX+col*g.dx;
                if (x>=width || x+bw<=0) continue;
                if (labels==tiers.size()) tiers.push_back(text(tierLayer));
                TextBox* t=tiers[labels++];
                t->setCoord(x,0,bw,23);
                t->setCaption(std::string(Tr("Tier"))+" "+number(columnLevels[col]));
                t->setTextColour(Colour(.89f,.75f,.49f));
                t->setVisible(true);
            }
            // Layout assigns at most one node per cell. The clipped viewport
            // already bounds the card pool, including partial cells on both
            // sides. A fixed cap could drop visible cards on high DPI screens.
            const size_t routeBudget=std::max<size_t>(4096,
                size_t(width/g.dx+2)*size_t(height/g.dy+2)*12);
            // Reserve whole routes for the highlighted branch and draw it last.
            for (int pass=0;pass<2;++pass)
            {
                if (pass==1 && focused<0) break;
                const size_t budget=(pass==0 && focused>=0) ? routeBudget*3/4 : routeBudget;
                for (int i=0;i<int(nodes.size());++i)
                {
                    const auto pos=layout.pos[i];
                    if (pos.col<0) continue;
                    const int x=originX+g.dx*pos.col, y=originY+g.dy*pos.row;
                    if (!pass && x<width && x+bw>0 && y<height && y+bh>0)
                        drawTile(used,i,x,y,bw,bh);
                    if (lines+8>budget) continue;
                    for (size_t j=0;j<nodes[i].parents.size() && lines+8<=budget;++j)
                    {
                        const int p=nodes[i].parents[j];
                        const auto from=layout.pos[p];
                        if (from.col<0) continue;
                        const bool up=lineage[p]<0 && (i==focused || lineage[i]<0);
                        const bool down=lineage[i]>0 && (p==focused || lineage[p]>0);
                        if ((up || down)!=(pass!=0)) continue;
                        const int sx=originX+g.dx*from.col, sy=originY+g.dy*from.row;
                        if (std::min(x,sx)>width+24 || std::max(x,sx)+bw+24<0 ||
                            std::min(y,sy)>height+10 || std::max(y,sy)+bh+10<0) continue;
                        const Colour c=up ? Colour(.97f,.72f,.30f) : down ? Colour(.38f,.76f,.86f) : Colour(.34f,.33f,.30f);
                        const ResearchView::Route path(g,sx,sy,x,y);
                        for (int k=1;k<=path.last;++k)
                            edge(lines,path.x[k-1],path.y[k-1],path.x[k],path.y[k],c);
                        const int mid=y+bh/2;
                        for (int a=1;a<=3;++a) edge(lines,x-2*a,mid-a,x-2*a,mid+a,c);
                    }
                }
            }
        }

        void translate()
        {
            translated=false;
            if (dirty || list) return;
            camera.clamp(layout.cols,layout.rows,viewport->getWidth(),viewport->getHeight(),icons);
            const int x=int(camera.x), y=int(camera.y);
            if (!region.covers(x,y)) { dirty=true; return; }
            const int left=x-region.x-ResearchView::Region::PadX;
            const int top=y-region.y-ResearchView::Region::PadY;
            if (plane->getLeft()!=left || plane->getTop()!=top) plane->setPosition(left,top);
            if (tierLayer->getLeft()!=left) tierLayer->setPosition(left,0);
            iconWork=true;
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

        static Widget* nested(Widget* tab,const char* name)
        {
            for (size_t i=0;i<tab->getChildCount();++i)
            {
                Widget* w=child(tab->getChildAt(i),name);
                if (w) return w;
            }
            return NULL;
        }

        bool attach(Widget* tab)
        {
            Widget* bp=nested(tab,"BlueprintsAvailablePanel");
            Widget* description=nested(tab,"ResearchDescriptionPanel1");
            Widget* queue=nested(tab,"ResearchQueueList");
            Widget* message=nested(tab,"ResearchBenchMessage");
            if (!bp || !description || !queue || !message || message->getParent()!=queue->getParent()) return false;
            retired[0].set(child(tab,"ResearchTypeList"));
            retired[1].set(child(tab,"lbResearchTypes"));
            retired[2].set(child(tab,"lbResearchBlueprints"));
            retired[3].set(child(tab,"lbResearchDescription"));
            retired[4].set(bp->getParent());
            retired[5].set(description->getParent());
            moved[0].set(queue->getParent());
            moved[1].set(queue);
            moved[2].set(message);
            moved[3].set(child(tab,"lbResearchQueue"));
            for (int j=0;j<6;++j) if (!retired[j].get()) return false;
            for (int j=0;j<4;++j) if (!moved[j].get()) return false;
            if (!root.get() || !toolbar.get() || !detail.get() || root.get()->getParent()!=tab) create(tab);
            return true;
        }

        void resize(int w,int h)
        {
            const ResearchView::Page page(w,h);
            const int right=8+page.left+page.gap, top=8+page.header, side=page.side;
            pageWidth=w; pageHeight=h;
            root.get()->setCoord(8,top,page.left,page.body);
            toolbar.get()->setCoord(8,8,w,34);
            moved[3].get()->setCoord(right,top,side,26);
            moved[0].get()->setCoord(right,top+26,side,page.queue-26);
            moved[1].get()->setCoord(8,7,side-16,page.queue-40);
            moved[2].get()->setCoord(12,10,side-24,page.queue-46);
            detail.get()->setCoord(right,top+page.queue+page.gap,side,page.details);
            scroll->setCoord(0,0,side,page.details-40);
            detailWidth=side-52;
            place(Add,0,page.details-36,side,36,Tr("Queue"));
            fit=dirty=detailDirty=true;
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
            Widget* tab=screen->getTab(2);
            if (!tab || !tab->getInheritedVisible() || tab->getWidth()<856 || tab->getHeight()<366)
            {
                if (active) close();
                return;
            }
            if (active && (owner!=tech || !root.get() || !toolbar.get() || !detail.get() ||
                root.get()->getParent()!=tab || !moved[0].get() || !moved[1].get() || !moved[2].get() ||
                !moved[3].get() || !retired[0].get())) close();
            if (!active)
            {
                if (!attach(tab))
                {
                    failed=true;
                    ErrorLog("UITweaks: unsupported research layout, using native list");
                    return;
                }
                owner=tech;
                active=true;
                native(true);
                resize(tab->getWidth()-16,tab->getHeight()-16);
            }
            else if (pageWidth!=tab->getWidth()-16 || pageHeight!=tab->getHeight()-16)
                resize(tab->getWidth()-16,tab->getHeight()-16);
            if (rebuild) snapshot();
            if (entries.empty()) { close(); failed=true; ErrorLog("UITweaks: no technologies found"); return; }
            if (pending>=0 || listChoice>=0) action(screen,tech);
            if (relayout) arrange();
            if (!root.get()->getVisible())
            {
                root.get()->setVisible(true);
                toolbar.get()->setVisible(true);
                detail.get()->setVisible(true);
            }
            auto input=MyGUI::InputManager::getInstancePtr();
            if (!input) return;
            if (pan.down)
            {
                if (!input->isCaptureMouse() || !(GetAsyncKeyState(VK_LBUTTON)&0x8000)) pan.end();
                else
                {
                    const auto mouse=input->getMousePosition();
                    motion(mouse.left,mouse.top);
                }
            }
            if (translated) translate();
            int focus=pan.down ? focused : (dirty ? -1 : hit(input->getMouseFocusWidget()));
            if (focus<0) focus=selected;
            if (focused!=focus)
            {
                focused=focus;
                relations.mark(nodes,focused,lineage);
                dirty=true;
            }
            if (dirty) paint(tech);
            else if (!pan.down && DWORD(GetTickCount()-refresh)>=600) updateStates(tech);
            if (!pan.down || detailDirty) details(tech,focused);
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
