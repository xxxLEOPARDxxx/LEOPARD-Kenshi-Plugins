#pragma once
#include "QuickSlotData.h"

// Included in UITSavePreviews after the game-thread and path helpers.
// Route requests by name, never the SaveInfo overload used by the browser.
namespace QuickSlots
{
    static int count=1;
    static bool ready=false;
    static void (*nextSave)(SaveManager*,const std::string&,bool)=NULL;
    static void (*nextLoad)(SaveManager*,const std::string&)=NULL;
    struct Ticket
    {
        int n;
        std::string root,slot;
        bool accepted;
        Ticket():n(0),accepted(false){}
        void reset(){n=0;accepted=false;root.clear();slot.clear();}
    };
    static Ticket ticket;
    static void saveRequest(SaveManager* manager,const std::string& requested,bool automatic)
    {
        if(!ready||!OnMain()||manager->signal){nextSave(manager,requested,automatic);return;}
        if(!ticket.accepted)ticket.reset();
        if(count<=1||automatic||requested!="quicksave"||manager->isVisible())
        {nextSave(manager,requested,automatic);return;}
        // Never rotate again while the native copy is in flight.
        if(ticket.accepted)return;
        std::string root,slot,numbered;
        int n=0;
        try
        {
            root=FullPath(manager->getSavePath());
            n=QuickSlotData::choose(root,count,true);
            if(n>0)
            {
                numbered=QuickSlotData::name(n);
                slot=FullPath(QuickSlotData::path(root,n));
                if(slot.empty())n=0;
            }
        }
        catch(...){n=0;}
        if(n<=0)
        {
            ErrorLog("UITweaks: no safe numbered quicksave destination");
            if(ou)ou->showPlayerAMessage(Tr("No safe quicksave slot. Save manually."),true);
            return;
        }
        nextSave(manager,numbered,automatic);
        if(manager->signal==SaveManager::SAVEGAME&&manager->name==numbered)
        {
            ticket.reset();ticket.root.swap(root);ticket.slot.swap(slot);ticket.n=n;
            if(debug)DebugLog("UITweaks: requested "+numbered);
        }
    }
    static void loadRequest(SaveManager* manager,const std::string& requested)
    {
        std::string numbered;
        if(ready&&count>1&&requested=="quicksave"&&OnMain()&&!manager->isVisible())
        {
            int n=-1;
            try
            {
                n=QuickSlotData::choose(FullPath(manager->getSavePath()),count,false);
                if(n>0)numbered=QuickSlotData::name(n);
            }
            catch(...){n=-1;}
            if(n<0)
            {
                ErrorLog("UITweaks: cannot resolve latest quicksave");
                if(ou)ou->showPlayerAMessage(Tr("Quicksave index unavailable. Load the new save from the menu."),true);
                return;
            }
        }
        nextLoad(manager,numbered.empty()?requested:numbered);
    }
    static void bind(const std::string& path,bool accepted)
    {
        if(!ticket.n||(!accepted&&ticket.accepted))return;
        try
        {
            if(accepted&&!ticket.accepted&&!_stricmp(FullPath(path).c_str(),ticket.slot.c_str()))
            {ticket.accepted=true;return;}
        }
        catch(...){ErrorLog("UITweaks: cannot verify quicksave destination");}
        ticket.reset();
    }
    static void finish(const std::string& path,bool success)
    {
        if(!ticket.accepted)return;
        try
        {
            if(success&&!_stricmp(FullPath(path).c_str(),ticket.slot.c_str())&&
               !QuickSlotData::record(ticket.root,ticket.n))
            {
                ErrorLog("UITweaks: quicksave completed but its index could not be updated");
                if(ou)ou->showPlayerAMessage(Tr("Quicksave index unavailable. Load the new save from the menu."),true);
            }
        }
        catch(...){ErrorLog("UITweaks: quicksave index failed");}
        ticket.reset();
    }
    static void install()
    {
        typedef void (SaveManager::*LoadName)(const std::string&);
        ready=KenshiLib::AddHook(KenshiLib::GetRealAddress(static_cast<LoadName>(&SaveManager::load)),loadRequest,&nextLoad)==KenshiLib::SUCCESS&&
              KenshiLib::AddHook(KenshiLib::GetRealAddress(&SaveManager::save),saveRequest,&nextSave)==KenshiLib::SUCCESS;
        if(!ready)ErrorLog("UITweaks: numbered quicksaves unavailable, using native quicksave");
    }
}
