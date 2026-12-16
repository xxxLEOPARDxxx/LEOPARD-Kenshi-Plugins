// Included inside BuildModeGizmo.cpp's private namespace.
namespace BuildPreviews
{
    namespace UI = MyGUI;
    typedef BuildModeWindow::BuildingGroup Group;
    static_assert(offsetof(BuildModeWindow, buildingsList) == 0x160, "BuildModeWindow ABI");
    static_assert(offsetof(BuildModeWindow, currentBuildingInfo) == 0x128, "building pointer ABI");
    static_assert(sizeof(Group) == 0x48, "building group ABI");

    struct Cost
    {
        std::string texture;
        UI::UString caption, fallback;
        int x, y, width;
        bool loaded;
        Cost() : x(0), y(0), width(0), loaded(false) {}
    };
    struct Entry
    {
        GameData* building;
        std::vector<Cost> costs;
        UI::UString title;
        int top, height, titleHeight, measuredWidth, measuredLine;
        bool attempted;
        std::string texture;
        Entry() : building(NULL), top(0), height(0), titleHeight(0), measuredWidth(0), measuredLine(0), attempted(false) {}
    };
    struct Chip
    {
        UI::ImageBox* image;
        UI::TextBox* text;
    };
    struct Slot
    {
        UI::Button* button;
        UI::ImageBox* image;
        UI::TextBox* title;
        std::vector<Chip> costs;
        size_t index;
        Slot() : button(NULL), image(NULL), title(NULL), index(UI::ITEM_NONE) {}
    };

    // The window destroys both list widgets on exit. Only these two references
    // register unlink callbacks. No per-item registrations or global GUI walks.
    WidgetRef* const nativeRef = new WidgetRef();
    WidgetRef* const viewRef = new WidgetRef();
    BuildModeWindow* window = NULL;
    GameWorld* world = NULL;
    PlayerInterface* player = NULL;
    UI::Widget* pressed = NULL;
    size_t pressedIndex = UI::ITEM_NONE;
    bool dirty = false, faulted = false, replaced = false;
    UI::TextBox* measure = NULL;
    std::vector<Entry> entries;
    std::vector<Slot> slots;
    size_t selected = UI::ITEM_NONE;
    GameData* variant = NULL;
    int line = 0, thumb = 0, rowWidth = 0, lastOffset = -1;
    DWORD lastRender = 0;
    bool pending = false, reflow = false;
    void (*original)(BuildModeWindow*) = NULL;

    UI::ScrollView* view() { return static_cast<UI::ScrollView*>(viewRef->get()); }
    UI::ListBox* list() { return static_cast<UI::ListBox*>(nativeRef->get()); }

    void reset()
    {
        pressed = NULL;
        if (view()) view()->setVisible(false);
        if (list() && replaced) list()->setVisible(true);
        replaced = false;
        entries.clear();
        selected = UI::ITEM_NONE;
        variant = NULL;
        pending = reflow = false;
        if (!view())
        {
            measure = NULL;
            slots.clear();
        }
    }

    void detach()
    {
        reset();
        if (view()) UI::Gui::getInstance().destroyWidget(view());
        viewRef->reset();
        nativeRef->reset();
        slots.clear();
        measure = NULL;
        window = NULL;
        world = NULL;
        player = NULL;
    }

    bool sameWorld()
    {
        return ou && ou == world && player && player == ou->player;
    }

    void fail()
    {
        if (!faulted)
            ErrorLog("BuildModeGizmo: building preview failed, returning to native list");
        faulted = true;
        reset();
    }

    void listed(BuildModeWindow* w)
    {
        original(w);
        if (!w || w->levelEditorMode || !w->buildingsList || faulted) return;
        try
        {
            if (list() != w->buildingsList || !sameWorld())
            {
                detach();
                nativeRef->set(w->buildingsList);
            }
            pressed = NULL;
            world = ou;
            player = ou ? ou->player : NULL;
            window = w;
            dirty = true;
        }
        catch (...) { fail(); }
    }

    int bulk(GameData* b)
    {
        ogre_unordered_map<std::string, int>::type::const_iterator it = b->idata.find("build materials");
        return it == b->idata.end() ? 0 : it->second;
    }

    GameData* candidate(const Group& group, bool active)
    {
        BuildPreviewPolicy::Candidate best;
        for (size_t i = 0; i < group.buildings.size(); ++i)
        {
            GameData* b = group.buildings[i];
            if (!b) continue;
            if (active && b == window->currentBuildingInfo) return b;
            best.consider(static_cast<int>(i), bulk(b), window->playerResearch->isBuildingResearched(b));
        }
        return best.index < 0 ? NULL : group.buildings[best.index];
    }

    std::string itemTexture(GameData* item)
    {
        if (!item) return "";
        ogre_unordered_map<std::string, std::string>::type::const_iterator it = item->filesdata.find("icon");
        std::string name;
        if (it != item->filesdata.end())
            name = it->second.substr(it->second.find_last_of("\\/") + 1);
        if (name.empty()) name = item->stringID + ".png";
        try
        {
            if (Ogre::ResourceGroupManager::getSingleton().resourceExistsInAnyGroup(name)) return name;
        }
        catch (...) { ErrorLog("BuildModeGizmo: could not check material icon " + name); }
        return "";
    }

    void addCost(Entry& e, GameData* item, const std::string& id, int quantity)
    {
        if (quantity <= 0 || quantity == INT_MAX) return;
        char count[24];
        sprintf_s(count, "x%d", quantity);
        Cost c;
        c.texture = itemTexture(item);
        std::string name = item ? item->name : id;
        std::string label(count);
        label += " ";
        for (size_t i = 0; i < name.size(); ++i)
        {
            label += name[i];
            if (name[i] == '#') label += '#';
        }
        c.fallback = label;
        if (c.texture.empty()) c.caption = c.fallback;
        else c.caption = count;
        e.costs.push_back(c);
    }

    void readCosts(Entry& e)
    {
        const Ogre::vector<GameDataReference>::type* refs =
            e.building->getReferenceListIfExists("construction");
        if (refs)
            for (size_t j = 0; j < refs->size(); ++j)
            {
                const GameDataReference& r = (*refs)[j];
                addCost(e, r.getPtr(&ou->gamedata), r.sid, r.values.value[0]);
            }
        const int n = bulk(e.building);
        if (BuildPreviewPolicy::useBulk(refs ? refs->size() : 0, n))
            addCost(e, ou->gamedata.getData("580-gamedata.base"), "580-gamedata.base", n);
        if (e.costs.empty())
        {
            Cost empty;
            empty.caption = Tr("No materials");
            e.costs.push_back(empty);
        }
    }

    UI::TextBox* textBox(UI::Widget* parent)
    {
        UI::TextBox* t = parent->createWidget<UI::TextBox>("Kenshi_TextboxStandardText",
            UI::IntCoord(0,0,1,1), UI::Align::Default);
        t->setNeedMouseFocus(false);
        t->setTextAlign(UI::Align::Left | UI::Align::VCenter);
        return t;
    }

    UI::ImageBox* imageBox(UI::Widget* parent)
    {
        UI::ImageBox* img = parent->createWidget<UI::ImageBox>("ImageBox",
            UI::IntCoord(0,0,1,1), UI::Align::Default);
        img->setNeedMouseFocus(false);
        return img;
    }

    void wheel(UI::Widget*, int rel)
    {
        if (!view() || !replaced || !rel) return;
        UI::IntPoint p = view()->getViewOffset();
        p.top += (rel > 0 ? 1 : -1) * (line * 2 + 10);
        view()->setViewOffset(p);
    }

    void press(UI::Widget* sender, int, int, UI::MouseButton button)
    {
        pressed = NULL;
        if (button != UI::MouseButton::Left || dirty || !replaced) return;
        for (size_t i = 0; i < slots.size(); ++i)
            if (slots[i].button == sender)
            {
                pressed = sender;
                pressedIndex = slots[i].index;
                return;
            }
    }

    void click(UI::Widget* sender)
    {
        bool valid = pressed == sender;
        pressed = NULL;
        if (!valid || !list() || !window || !sameWorld() || list() != window->buildingsList ||
            !view() || !view()->getInheritedVisible() || !replaced || dirty || !g_buildPreviews || !g_enabled) return;
        for (size_t i = 0; i < slots.size(); ++i)
        {
            if (slots[i].button != sender) continue;
            size_t k = slots[i].index;
            if (k != pressedIndex || k >= entries.size() || k >= list()->getItemCount()) return;
            const Group* group = list()->getItemDataAt<Group>(k, false);
            if (!group || std::find(group->buildings.begin(), group->buildings.end(),
                                    entries[k].building) == group->buildings.end())
            {
                dirty = true;
                return;
            }
            // Keep the original list as the source of truth, including all
            // research checks, placement, variant arrows and Search bar hooks.
            list()->setIndexSelected(k);
            window->buildingSelected(list(), k);
            return;
        }
    }

    void prepareView()
    {
        if (!view())
        {
            // A hidden view may have been destroyed since reset().
            slots.clear();
            measure = NULL;
            pressed = NULL;
            lastOffset = -1;
            UI::ScrollView* v = list()->getParent()->createWidget<UI::ScrollView>(
                "Kenshi_ScrollView", list()->getCoord(), UI::Align::Default);
            v->setVisible(false);
            viewRef->set(v);
            v->setVisibleHScroll(false);
            v->setCanvasAlign(UI::Align::Left | UI::Align::Top);
            v->eventMouseWheel += UI::newDelegate(&wheel);
            measure = textBox(v);
            measure->setVisible(false);
        }
        view()->setCoord(list()->getCoord());
        measure->setCaption("Ag");
        line = (std::max)(21, (std::max)(measure->getTextSize().height, measure->getFontHeight()) + 4);
        thumb = 2 * line;
    }

    // Measure with the actual skin font. Prefer word boundaries, but also
    // split unspaced Chinese names. Never split a UTF-16 surrogate pair.
    void title(Entry& e, const UI::UString& name, int width)
    {
        e.title = "";
        e.titleHeight = line;
        size_t start = 0;
        while (start < name.length())
        {
            UI::UString rest = name.substr(start);
            measure->setCaption(rest);
            if (measure->getTextSize().width <= width || rest.length() < 2)
            {
                e.title.append(rest);
                break;
            }
            size_t lo = 1, hi = rest.length();
            while (hi > lo + 1)
            {
                size_t mid = lo + (hi - lo)/2;
                measure->setCaption(rest.substr(0, mid));
                if (measure->getTextSize().width <= width) lo = mid;
                else hi = mid;
            }
            size_t cut = lo;
            while (cut > lo/2 && rest[cut] != ' ') --cut;
            if (cut <= lo/2) cut = lo;
            if (rest[cut] >= 0xDC00 && rest[cut] <= 0xDFFF) cut = cut == 1 ? 2 : cut - 1;
            e.title.append(rest, 0, cut);
            start += cut;
            while (start < name.length() && name[start] == ' ') ++start;
            if (start < name.length())
            {
                e.title.append(1, '\n');
                e.titleHeight += line;
            }
        }
    }

    int arrange(int width)
    {
        rowWidth = width - 4;
        const int usable = rowWidth - thumb - 20;
        if (usable < 90) return 0;
        int top = 0;
        for (size_t i = 0; i < entries.size(); ++i)
        {
            Entry& e = entries[i];
            if (e.measuredWidth == usable && e.measuredLine == line)
            {
                e.top = top;
                top += e.height;
                continue;
            }
            e.measuredWidth = usable;
            e.measuredLine = line;
            title(e, list()->getItemNameAt(i), usable - 4);
            BuildPreviewPolicy::Flow flow(usable);
            for (size_t j = 0; j < e.costs.size(); ++j)
            {
                Cost& c = e.costs[j];
                measure->setCaption(c.caption);
                int icon = c.texture.empty() ? 0 : line + 3;
                c.x = flow.put(icon + (std::max)(16, measure->getTextSize().width) + 6);
                c.y = line * (flow.lines - 1);
                c.width = flow.next - c.x;
            }
            e.top = top;
            e.height = e.titleHeight + flow.lines * line + 10;
            top += e.height;
        }
        return top;
    }

    bool rebuild(bool category)
    {
        pressed = NULL;
        if (!window->playerResearch || !ou || !list()->getParent() || !list()->getItemCount())
            return false;
        prepareView();
        UI::ScrollView* v = view();
        int offset = category ? 0 : -v->getViewOffset().top;
        const size_t previous = selected;
        selected = list()->getIndexSelected();
        variant = window->currentBuildingInfo;
        if (category) entries.clear();
        entries.resize(list()->getItemCount());
        for (size_t i = 0; i < entries.size(); ++i)
        {
            if (!BuildPreviewPolicy::refreshGroup(category, i, previous, selected)) continue;
            const Group* group = list()->getItemDataAt<Group>(i, false);
            if (!group) return false;
            GameData* chosen = candidate(*group, selected == i);
            if (!chosen) return false;
            Entry& e = entries[i];
            if (e.building != chosen)
            {
                e = Entry();
                e.building = chosen;
                readCosts(e);
            }
        }
        // Preserve the measured width when only the active variant changed.
        if (category) v->setCanvasSize(1, v->getHeight() + 50);
        int h = arrange(v->getViewCoord().width);
        if (!h) return false;
        v->setCanvasSize(1, h);
        if (v->getViewCoord().width != rowWidth + 4)
            h = arrange(v->getViewCoord().width);
        if (!h) return false;
        v->setCanvasSize(rowWidth + 4, h);
        int viewport = v->getViewCoord().height;
        if (selected < entries.size())
        {
            const Entry& e = entries[selected];
            if (e.top < offset) offset = e.top;
            else if (e.top + e.height > offset + viewport)
                offset = (std::min)(e.top, e.top + e.height - viewport);
        }
        v->setViewOffset(UI::IntPoint(0, -offset));
        lastOffset = -1;
        if (g_debug && category)
        {
            char msg[128];
            sprintf_s(msg, "BuildModeGizmo: preview list, %u groups, width %d, line %d",
                static_cast<unsigned>(entries.size()), rowWidth, line);
            DebugLog(msg);
        }
        return true;
    }

    bool loadMaterial(const std::string& name)
    {
        try
        {
            // MyGUI can otherwise show a blank texture on first use.
            Ogre::TexturePtr t = Ogre::TextureManager::getSingleton().load(
                name, Ogre::ResourceGroupManager::AUTODETECT_RESOURCE_GROUP_NAME);
            return !t.isNull() && t->getWidth() && t->getHeight();
        }
        catch (...)
        {
            ErrorLog("BuildModeGizmo: could not load material icon " + name);
            return false;
        }
    }

    void paint(Slot& s, size_t index)
    {
        Entry& e = entries[index];
        if (!s.button)
        {
            s.button = view()->createWidget<UI::Button>("Kenshi_Button1",
                UI::IntCoord(0,0,1,1), UI::Align::Default);
            s.button->eventMouseButtonPressed += UI::newDelegate(&press);
            s.button->eventMouseButtonClick += UI::newDelegate(&click);
            s.button->eventMouseWheel += UI::newDelegate(&wheel);
            s.image = imageBox(s.button);
            s.title = textBox(s.button);
        }
        s.index = index;
        s.button->setCoord(2, e.top, rowWidth, e.height - 2);
        s.button->setStateSelected(index == selected);
        s.button->setVisible(true);
        s.image->setCoord(6, (e.height - 2 - thumb)/2, thumb, thumb);
        s.image->setVisible(!e.texture.empty());
        if (!e.texture.empty()) s.image->setImageTexture(e.texture);
        if (!e.attempted) pending = true;
        const int x = thumb + 12;
        s.title->setCoord(x, 4, rowWidth - x - 8, e.titleHeight);
        s.title->setCaption(e.title);
        while (s.costs.size() < e.costs.size())
        {
            Chip chip = {imageBox(s.button), textBox(s.button)};
            s.costs.push_back(chip);
        }
        for (size_t j = 0; j < s.costs.size(); ++j)
        {
            Chip& chip = s.costs[j];
            bool shown = j < e.costs.size();
            chip.text->setVisible(shown);
            chip.image->setVisible(false);
            if (!shown) continue;
            Cost& c = e.costs[j];
            int y = e.titleHeight + 4 + c.y;
            int icon = 0;
            if (!c.texture.empty() && !c.loaded)
            {
                c.loaded = loadMaterial(c.texture);
                if (!c.loaded)
                {
                    c.texture.clear();
                    c.caption = c.fallback;
                    e.measuredWidth = 0;
                    reflow = true;
                }
            }
            if (c.loaded)
            {
                chip.image->setCoord(x + c.x, y, line, line);
                chip.image->setImageTexture(c.texture);
                chip.image->setVisible(true);
                icon = line + 3;
            }
            chip.text->setCoord(x + c.x + icon, y, c.width - icon, line);
            chip.text->setCaption(c.caption);
        }
    }

    void fill()
    {
        int offset = -view()->getViewOffset().top;
        if (offset == lastOffset) return;
        pressed = NULL;
        bool force = lastOffset < 0;
        lastOffset = offset;
        const int end = offset + view()->getViewCoord().height;
        size_t used = 0;
        pending = false;
        size_t first = 0, hi = entries.size();
        while (first < hi)
        {
            const size_t mid = first + (hi - first)/2;
            if (entries[mid].top + entries[mid].height <= offset) first = mid + 1;
            else hi = mid;
        }
        for (size_t k = first; k < entries.size() && entries[k].top < end; ++k)
        {
            if (used == slots.size()) slots.push_back(Slot());
            Slot& slot = slots[used++];
            if (force || slot.index != k) paint(slot, k);
            if (!entries[k].attempted) pending = true;
        }
        for (; used < slots.size(); ++used)
        {
            slots[used].index = UI::ITEM_NONE;
            slots[used].button->setVisible(false);
        }
    }

    void thumbnail()
    {
        if (!pending || !au || !au->render || !au->render->renderToTextureIconMachine) return;
        DWORD now = GetTickCount();
        if (now - lastRender < 100) return;
        for (size_t i = 0; i < slots.size(); ++i)
        {
            Slot& slot = slots[i];
            if (slot.index >= entries.size()) continue;
            Entry& e = entries[slot.index];
            if (e.attempted) continue;
            e.attempted = true;
            if (!BuildPreviewPolicy::safeIconId(e.building->stringID)) continue;
            lastRender = now;
            // Same cached PNG lookup and fallback render as the game panel.
            // One outstanding visible icon per tick, never an entire category.
            try
            {
                au->render->renderToTextureIconMachine->renderBuilding(
                    e.building, e.texture, iVector2(128, 128), -90.0f, 30.0f);
                if (!e.texture.empty())
                {
                    slot.image->setImageTexture(e.texture);
                    slot.image->setVisible(true);
                }
            }
            catch (...)
            {
                e.texture.clear();
                ErrorLog("BuildModeGizmo: preview texture failed for " + e.building->stringID);
            }
            return;
        }
        pending = false;
    }

    void tick()
    {
        if (!window) return;
        try
        {
            if (!list() || (replaced && !view()) || !sameWorld())
            {
                detach();
                return;
            }
            if (!g_enabled || !g_buildPreviews || faulted)
            {
                if (replaced) reset();
                dirty = true;
                return;
            }
            if (!dirty && !replaced) return;
            UI::Widget* parent = list()->getParent();
            if (!parent || !parent->getInheritedVisible()) return;
            if (dirty || reflow || entries.size() != list()->getItemCount() ||
                selected != list()->getIndexSelected() || variant != window->currentBuildingInfo ||
                !view() || view()->getCoord() != list()->getCoord())
            {
                bool category = dirty || entries.size() != list()->getItemCount();
                dirty = reflow = false;
                if (!rebuild(category))
                {
                    reset();
                    if (g_debug) DebugLog("BuildModeGizmo: keeping original list for this category");
                    return;
                }
            }
            fill();
            if (!replaced)
            {
                replaced = true;
                list()->setVisible(false);
                view()->setVisible(true);
            }
            if (view()->getInheritedVisible()) thumbnail();
        }
        catch (...) { fail(); }
    }
}
