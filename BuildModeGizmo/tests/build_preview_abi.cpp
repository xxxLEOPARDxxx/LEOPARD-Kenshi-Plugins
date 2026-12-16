// Compile only with VC10 x64, /MD /DNDEBUG. Native ListBox::getItemDataAt
// is an inline SDK method: fail fast if a future header changes the layout.
#include <mygui/MyGUI_Button.h>
#include <mygui/MyGUI_Any.h>
#include <mygui/MyGUI_EventPair.h>
#include <mygui/MyGUI_IItem.h>
#include <mygui/MyGUI_IItemContainer.h>
#include <mygui/MyGUI_IBItemInfo.h>
#define private public
#include <mygui/MyGUI_ListBox.h>
#undef private
#include <kenshi/gui/BuildModeWindow.h>
#include <kenshi/GameData.h>
static_assert(offsetof(MyGUI::ListBox, mItemsInfo) == 0x608, "MyGUI item vector");
static_assert(sizeof(MyGUI::ListBox::PairItem) == 72, "native list stride");
static_assert(offsetof(MyGUI::ListBox::PairItem, second) == 0x40, "Any offset");
static_assert(offsetof(BuildModeWindow, playerResearch) == 0xd0, "research gates");
static_assert(offsetof(BuildModeWindow::BuildingGroup, buildings) == 0x28, "building list");
static_assert(offsetof(GameDataReference, ptr) == 0x38, "cost reference ABI");
