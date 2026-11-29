"""Check cold-load and added queue rows with the production geometry helpers."""
import os
from pathlib import Path
import subprocess

tests = Path(__file__).resolve().parent
source = (tests.parent / "UITweaks.cpp").read_text(encoding="utf-8-sig")
out = tests / "_generated"
out.mkdir(exist_ok=True)

# An installed ItemBox delegate must retain a positive height until process exit.
reload_settings = source.split("    void LoadSettings()", 1)[1].split("\n    }", 1)[0]
assert '"QueueRowHeight"' not in reload_settings, "MCM reload can change an active ItemBox's height to zero"
queue_setting = next(line for line in source.splitlines() if 'api->integer(api, "Tweaks", "QueueRowHeight"' in line)
assert queue_setting.endswith("30, 0, 80, MCM_RESTART);"), "QueueRowHeight requires a restart"
startup = source.split("__declspec(dllexport) void startPlugin()", 1)[1]
assert startup.count('"QueueRowHeight"') == 1



def function(name):
    start = source.find("    void " + name + "(")
    if start < 0 and name == "FitQueueRow":
        return ""
    assert start >= 0, name
    end = source.index("\n    }", source.index("{", start)) + len("\n    }")
    return source[start:end]


fixture = r'''
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
namespace MyGUI {
struct IntSize { int width, height; };
struct IntCoord {
    int left, top, width, height;
    IntCoord(int x, int y, int w, int h) : left(x), top(y), width(w), height(h) {}
    bool operator!=(const IntCoord& rhs) const {
        return left != rhs.left || top != rhs.top || width != rhs.width || height != rhs.height;
    }
};
struct Widget {
    std::string name;
    Widget* parent;
    std::vector<Widget*> children;
    IntCoord coord;
    int changes;
    float alpha;
    bool visible, tagged;
    Widget(const char* name, int width, int height) : name(name), parent(NULL),
        coord(0, 0, width, height), changes(0), alpha(1), visible(true), tagged(false) {}
    void add(Widget& child) { children.push_back(&child); child.parent = this; }
    const std::string& getName() const { return name; }
    Widget* getParent() const { return parent; }
    size_t getChildCount() const { return children.size(); }
    Widget* getChildAt(size_t i) const { return children[i]; }
    int getWidth() const { return coord.width; }
    int getHeight() const { return coord.height; }
    int getLeft() const { return coord.left; }
    int getTop() const { return coord.top; }
    IntCoord getCoord() const { return coord; }
    bool getVisible() const { return visible; }
    float getAlpha() const { return alpha; }
    void setAlpha(float value) { alpha = value; }
    void setVisible(bool value) { visible = value; }
    void setSize(int width, int height) {
        const int delta = height - coord.height;
        coord.width = width;
        coord.height = height;
        for (size_t i = 0; i < children.size(); ++i)
            children[i]->coord.height += delta;
        ++changes;
    }
    void setCoord(const IntCoord& value) { coord = value; ++changes; }
};
struct ItemBox : Widget {
    int refreshes;
    bool vertical;
    int requestCoordItem;
    ItemBox(const char* name, bool mode) : Widget(name, 780, 500),
        refreshes(0), vertical(mode), requestCoordItem(0) {}
    IntSize getSize() const { IntSize size = { getWidth(), getHeight() }; return size; }
    bool getVerticalAlignment() const { return vertical; }
    void setVerticalAlignment(bool mode) {
        if (mode == vertical) return;
        vertical = mode;
        ++refreshes;
    }
    void setSize(const IntSize& size) {
        assert(size.width == getWidth() && size.height == getHeight());
        ++refreshes;
    }
};
int newDelegate(void (*)(ItemBox*, IntCoord&, bool)) { return 1; }
}
int g_rowHeight = 30, g_barInset = 5;
bool g_debug = false;
const char* TAG_ROWS = "rows";
const char* TAG_FILL = "fill";
const int FRAME_PX = 6;
void CoordItem(MyGUI::ItemBox*, MyGUI::IntCoord&, bool) {}
void DebugLog(const char*) {}
bool Tagged(MyGUI::Widget* w, const char*) { return w->tagged; }
void Tag(MyGUI::Widget* w, const char*) { w->tagged = true; }
bool EndsWith(const std::string& name, const char* suffix) {
    const std::string ending(suffix);
    return name.size() >= ending.size() &&
        name.compare(name.size() - ending.size(), ending.size(), ending) == 0;
}
MyGUI::Widget* FindChild(MyGUI::Widget* row, const char* suffix) {
    for (size_t i = 0; i < row->children.size(); ++i)
        if (EndsWith(row->children[i]->name, suffix)) return row->children[i];
    return NULL;
}
MyGUI::Widget* FindTagged(MyGUI::Widget* row, const char*) {
    return FindChild(row, "fill");
}
MyGUI::Widget* CreateFill(MyGUI::Widget*, MyGUI::Widget*) {
    assert(false);
    return NULL;
}
float BarShare(MyGUI::Widget* bar, float whole, MyGUI::Widget*) {
    return (std::min)(1.0f, bar->getWidth() / whole);
}
'''
fixture += "\n".join(map(function, ("SetRowHeight", "FitQueueRow", "AlignBar", "AlignBars")))
fixture += r'''
struct QueueRow {
    MyGUI::Widget cell, row, plate, name, value, remove, bar, fill;
    QueueRow(int slot, int initial, int progress, const char* rowName = "1_Root",
             int buttonWidth = 30, int width = 780) :
        cell("Cell", width, slot), row(rowName, width, initial), plate("", width - 80, initial - 6),
        name("1_ItemName", 670, initial), value("1_ItemValue", 670, initial),
        remove("1_RemoveButton", buttonWidth, initial - 6),
        bar("1_Progress", progress, 16), fill("fill", 0, 16) {
        cell.add(row); row.add(plate); row.add(name); row.add(value);
        row.add(remove); row.add(bar); row.add(fill);
        remove.coord.left = width - buttonWidth;
    }
};
int main() {
    MyGUI::ItemBox research("screen_ResearchQueueList", false), craft("screen_CraftQueue", true);
    SetRowHeight(&research);
    SetRowHeight(&craft);
    QueueRow loaded(30, 29, 670), added(30, 23, 335);
    research.add(loaded.cell);
    research.add(added.cell);
    AlignBars(&research, 0);
    if (loaded.row.getHeight() != added.row.getHeight()) {
        puts("FAIL: loaded and added rows have different visible heights");
        return 1;
    }
    assert(research.refreshes == 1 && craft.refreshes == 1);
    assert(!research.vertical && craft.vertical);
    if (loaded.plate.getHeight() != 27 || loaded.remove.getHeight() != 27 ||
        loaded.name.getHeight() != 27 || loaded.value.getHeight() != 27) {
        puts("FAIL: frame, remove button and captions must fit the same 27px row");
        return 1;
    }
    assert(loaded.row.getHeight() == 27 && loaded.cell.getHeight() == 30);
    assert(loaded.fill.getHeight() == 15 && loaded.fill.getWidth() == 690);
    assert(added.fill.getHeight() == 15 && added.fill.getWidth() == 345);
    assert(loaded.bar.getAlpha() == 0 && added.bar.getAlpha() == 0);
    for (int frame = 0; frame < 10; ++frame) {
        SetRowHeight(&research);
        AlignBars(&research, 0);
    }
    assert(research.refreshes == 1 && loaded.row.changes == 1 && added.row.changes == 1);
    assert(loaded.fill.changes == 1 && added.fill.changes == 1);
    assert(loaded.plate.changes == 1 && loaded.remove.changes == 1);
    assert(loaded.name.changes == 0 && loaded.value.changes == 0);
    QueueRow recipe(30, 28, 0, "2_Root", 24, 630);
    craft.add(recipe.cell);
    g_barInset = 0;
    AlignBars(&craft, 0);
    assert(recipe.plate.getHeight() == 27 && recipe.bar.getAlpha() == 1 && recipe.fill.changes == 0);
    if (loaded.remove.getWidth() != 27 || recipe.remove.getWidth() != 27) {
        puts("FAIL: close buttons in unequal queue widths must have the same square geometry");
        return 1;
    }
    assert(loaded.remove.getLeft() + 27 == loaded.row.getWidth());
    assert(recipe.remove.getLeft() + 27 == recipe.row.getWidth());
    assert(recipe.remove.getHeight() == 27 && recipe.remove.getTop() == 0);
    assert(recipe.remove.getLeft() >= recipe.plate.getWidth());
    AlignBars(&craft, 0);
    assert(recipe.remove.changes == 1);
    g_rowHeight = 0;
    QueueRow vanilla(24, 22, 0);
    AlignBars(&vanilla.cell, 0);
    assert(vanilla.row.changes == 0 && vanilla.remove.changes == 0);
    g_rowHeight = 16;
    QueueRow small(16, 15, 0);
    AlignBars(&small.cell, 0);
    assert(small.row.getHeight() == 15 && small.remove.getWidth() == 9 && small.remove.getHeight() == 9);
    g_rowHeight = 80;
    QueueRow tall(80, 75, 0);
    AlignBars(&tall.cell, 0);
    assert(tall.row.getHeight() == 77 && tall.plate.getHeight() == 77);
    assert(tall.remove.getWidth() == 27 && tall.remove.getHeight() == 27);
    assert(tall.remove.getTop() == 25);
    QueueRow narrow(80, 75, 0);
    narrow.plate.coord.width = 761;
    AlignBars(&narrow.cell, 0);
    assert(narrow.remove.getWidth() == 19 && narrow.remove.getLeft() == 761);
    QueueRow fitted(80, 77, 0);
    fitted.plate.coord.height = 77;
    AlignBars(&fitted.cell, 0);
    assert(fitted.row.changes == 0 && fitted.remove.getWidth() == 27);
    g_rowHeight = 30;
    QueueRow other(30, 29, 0, "OtherLayout"), drag(55, 51, 0);
    AlignBars(&other.cell, 0);
    AlignBars(&drag.cell, 0);
    assert(other.row.changes == 0 && drag.row.changes == 0);
    puts("PASS: cold research, added rows, craft, progress, repeat frames, custom heights and other layouts");
}
'''
p = out / "queue_geometry.cpp"
exe = out / "queue_geometry.exe"
p.write_text(fixture, encoding="utf-8")
vc = Path(r"C:\Program Files (x86)\Microsoft Visual Studio 10.0\VC")
sdk = Path(r"C:\Program Files\Microsoft SDKs\Windows\v7.1")
env = os.environ.copy()
env["INCLUDE"] = ";".join(map(str, (vc / "include", sdk / "Include")))
env["LIB"] = ";".join(map(str, (vc / "lib/amd64", sdk / "Lib/x64")))
env["PATH"] = str(vc / "bin/amd64") + ";" + env["PATH"]
subprocess.run([str(vc / "bin/amd64/cl.exe"), "/nologo", "/EHsc", "/MD",
                str(p), "/Fe" + str(exe), "/Fo" + str(p.with_suffix(".obj"))],
               env=env, cwd=out, check=True)
raise SystemExit(subprocess.run([str(exe)], cwd=out).returncode)
