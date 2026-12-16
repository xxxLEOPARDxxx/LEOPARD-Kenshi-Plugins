// Included inside ResearchTree::Tree. All detail widgets belong to the scroll canvas.
        void scrollLink(Widget*,int delta)
        {
            if (!active || !detail.get() || !delta) return;
            const int limit=std::max(0,scroll->getCanvasSize().height-scroll->getViewCoord().height);
            int y=scroll->getViewOffset().top+(delta>0 ? 56 : -56);
            scroll->setViewOffset(MyGUI::IntPoint(0,std::min(0,std::max(-limit,y))));
        }

        MyGUI::UString wrap(const std::string& value,int width,int& lines)
        {
            const MyGUI::UString input(value);
            MyGUI::UString result;
            lines=0;
            for (size_t start=0;start<input.length();)
            {
                const size_t end=input.find('\n',start);
                const size_t count=end==MyGUI::UString::npos ? input.length()-start : end-start;
                size_t hi=std::min<size_t>(count,256), lo=0;
                while (lo<hi)
                {
                    const size_t n=(lo+hi+1)/2;
                    measure->setCaption(input.substr(start,n));
                    if (measure->getTextSize().width<=width) lo=n;
                    else hi=n-1;
                }
                if (!lo && count) lo=1;
                if (lo<count)
                    for (size_t j=lo;j>lo/2;--j)
                        if (input[start+j]==' ') { lo=j; break; }
                if (lines++) result.append(1,'\n');
                result.append(input.substr(start,lo));
                start+=lo;
                if (lo==count && start<input.length()) ++start;
                while (start<input.length() && input[start]==' ') ++start;
            }
            return result;
        }

        void row(int& y,const std::string& value,Colour tint,int target=-1,const std::string& icon="")
        {
            if (value.empty()) return;
            if (usedRows==rows.size())
            {
                DetailRow r={};
                r.label=text(scroll);
                r.label->setTextAlign(MyGUI::Align::Left|MyGUI::Align::VCenter);
                rows.push_back(r);
            }
            DetailRow& r=rows[usedRows++];
            r.target=target;
            if (target>=0 && !r.link)
            {
                r.link=button(scroll);
                r.link->eventMouseWheel+=MyGUI::newDelegate(this,&Tree::scrollLink);
            }
            const bool picture=icons && !icon.empty();
            const int left=picture ? 36 : 6;
            const int width=detailWidth-left;
            const int available=width-(target>=0 ? 22 : 4);
            TextBox* t=target>=0 ? r.link : r.label;
            if (r.width!=available || r.source!=value)
            {
                r.source=value;
                r.width=available;
                int lines=0;
                t->setCaption(wrap(value,available,lines));
                r.height=std::max(target>=0 || picture ? 32 : 24,lines*22+(target>=0 ? 10 : 2));
            }
            const int height=r.height;
            if (r.link) r.link->setVisible(target>=0);
            r.label->setVisible(target<0);
            t->setCoord(left,y,width,height);
            t->setTextColour(tint);
            if (picture && !r.image)
            {
                r.image=scroll->createWidget<MyGUI::ImageBox>("ImageBox",IntCoord(0,0,28,28),MyGUI::Align::Default);
                r.image->setNeedMouseFocus(false);
            }
            if (!picture || icon!=r.icon)
            {
                r.icon=picture ? icon : "";
                r.attempted=false;
                if (r.image) r.image->setVisible(false);
                if (picture)
                {
                    const auto cached=textures.find(icon);
                    if (cached!=textures.end())
                    {
                        r.attempted=true;
                        if (!cached->second.empty())
                        {
                            r.image->setImageTexture(cached->second);
                            r.image->setVisible(true);
                        }
                    }
                }
            }
            if (picture) r.image->setCoord(4,y+(height-28)/2,28,28);
            y+=height+2;
        }

        void details(Research* tech,int index)
        {
            const DWORD now=GetTickCount();
            const bool changed=index!=detailIndex;
            if (!changed && !detailDirty && DWORD(now-detailRefresh)<600) return;
            if (!changed && !detailDirty && index<0) return;
            detailRefresh=now;
            GameData* d=data(index);
            const State s=d ? status(index,tech,now) : Blocked;
            const int bench=d ? tech->needsATechBench(d) : 0;
            const bool paid=d && (s==Done || s==Queued || tech->hasPaidFor(d));
            const Colour gold(.99f,.82f,.47f), plain(.86f,.84f,.79f);
            Button* b=controls[Add];
            b->setEnabled(d && index==selected && s==Ready);
            if (s==Missing && bench>0) b->setCaption(std::string(Tr("Research bench required"))+" "+number(bench));
            else b->setCaption(!d || s==Ready ? Tr("Queue") : stateText(s));
            const size_t previousRows=usedRows;
            const int current=-scroll->getViewOffset().top;
            if (changed && detailIndex==selected && selected>=0) pinnedOffset=current;
            const int offset=changed ? (index==selected ? pinnedOffset : 0) : current;
            int y=4;
            usedRows=0;
            if (!d) row(y,Tr("Select a technology to see its requirements and unlocks."),plain);
            else
            {
                row(y,entries[index].name,gold);
                std::string timing=std::string(Tr("Tier"))+" "+number(nodes[index].level)+"  |  "+entries[index].status;
                if (s!=Done) timing+="  |  "+tech->getETA(d,true);
                row(y,timing,colour(s));
                ResearchItem item(d);
                const int costs=item.data ? item.getNumDifferentCostItems() : 0;
                if (costs>0) row(y,paid ? Tr("Cost (paid)") : Tr("Cost"),gold);
                for (int j=0;j<costs;++j)
                {
                    GameData* cost=item.getCostItem(j);
                    if (!cost) continue;
                    const int n=item.getCostItemQuantity(j);
                    row(y,cost->name+" x"+number(n),colour(paid || tech->hasArtifact(cost,n) ? Done : Missing),-1,cost->stringID);
                }
                const auto refs=d->getReferenceListIfExists("requirements");
                if (bench>0 || (refs && !refs->empty())) row(y,Tr("Requirements"),gold);
                if (bench>0) row(y,std::string(Tr("Research bench required"))+" "+number(bench),colour(Missing));
                if (refs)
                    for (size_t j=0;j<refs->size();++j)
                    {
                        if ((*refs)[j].values.value[0]==INT_MAX) continue;
                        const std::string& id=(*refs)[j].sid;
                        const auto it=ids.find(id);
                        if (it!=ids.end())
                            row(y,entries[it->second].name,colour(status(it->second,tech,now)),it->second);
                        else
                        {
                            GameData* req=ou->gamedata.getData(id);
                            if (req) row(y,req->name,plain);
                        }
                    }
                // Unlocks and description are static while looking at the same
                // technology. Do not query or reflow all results on each ETA tick.
                if (!changed && !detailDirty && usedRows==fixedRows && y==fixedBottom)
                {
                    usedRows=previousRows;
                    return;
                }
                fixedRows=usedRows;
                fixedBottom=y;
                const char* labels[]={Tr("New building"),Tr("New item"),Tr("New armour"),Tr("New backpack"),
                    Tr("Weapon type"),Tr("Weapon model"),Tr("Crossbow"),Tr("Robotics"),Tr("Building upgrade")};
                bool header=false;
                for (size_t f=0;f<_countof(unlockKeys);++f)
                {
                    const auto results=d->getReferenceListIfExists(unlockKeys[f]);
                    if (!results) continue;
                    for (size_t j=0;j<results->size();++j)
                    {
                        if ((*results)[j].values.value[0]==INT_MAX) continue;
                        GameData* result=ou->gamedata.getData((*results)[j].sid);
                        if (!result) continue;
                        if (!header) { row(y,Tr("Unlocks"),gold); header=true; }
                        row(y,std::string(labels[f])+" - "+result->name,colour(Done),-1,result->stringID);
                    }
                }
                const auto description=d->sdata.find("description");
                if (description!=d->sdata.end()) row(y,description->second,plain);
            }
            for (size_t j=usedRows;j<previousRows;++j)
            {
                rows[j].label->setVisible(false);
                if (rows[j].link) rows[j].link->setVisible(false);
                if (rows[j].image) rows[j].image->setVisible(false);
                rows[j].icon.clear();
            }
            const int view=scroll->getViewCoord().height;
            scroll->setCanvasSize(detailWidth,std::max(view,y+6));
            scroll->setViewOffset(MyGUI::IntPoint(0,-std::min(offset,std::max(0,y+6-view))));
            detailIndex=index;
            detailDirty=false;
            detailWork=true;
        }
