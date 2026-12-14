// Both native naming popups use Unity InputField. Observe the editable value
// and native caret on the UI owner, including direct character renaming.
#include "name_input.h"
#include "name_input_echo.h"
#include "../core.h"
#include "../hooks.h"
#include "../refs.h"
#include "../unity.h"
#include "../modtext.h"
#include "../say.h"
#include "preferences.h"

namespace ui::name_input {
namespace {
ref::Class kPopup{"Last.UI.KeyInput","InputPopup"};
ref::Class kRename{"Last.UI.KeyInput","ChangeNamePopup"};
ref::Class kField{"UnityEngine.UI","InputField"};
ref::Class kEvent{"UnityEngine","Event"};
ref::Method mOpen{kPopup,"Open",0},mKey{kField,"KeyPressed",1},mDeselect{kField,"OnDeselect",1};
ref::Method mOpenRename{kRename,"OpenCallback",1};
ref::Method mCode{kEvent,"get_keyCode",0};
ref::Field fInput{kPopup,"inputField"},fText{kField,"m_Text"};
ref::Field fRenameInput{kRename,"inputField"};
ref::Field fAnchor{kField,"m_CaretPosition"},fFocus{kField,"m_CaretSelectPosition"};
struct Owner { void* popup; void* input; };
Owner owner{}; // UI owner only. Native close or deselection retires both identities.
using Open=void(*)(void*,const void*);
using OpenRename=void(*)(void*,void*,const void*);
using Key=int32_t(*)(void*,void*,const void*);
using Deselect=void(*)(void*,void*,const void*);
Open o_open;OpenRename o_open_rename;Key o_key;Deselect o_deselect;
void d_open(void* self,const void* mi) {
    o_open(self,mi);
    hooks::guarded("NameInput.Open",[=]{if(kPopup.is(self))owner={self,ref::rd<void*>(self,fInput)};});
}
void d_open_rename(void* self,void* default_value,const void* mi) {
    o_open_rename(self,default_value,mi);
    hooks::guarded("NameInput.OpenRename",[=]{if(kRename.is(self))owner={self,ref::rd<void*>(self,fRenameInput)};});
}
void d_deselect(void* self,void* event,const void* mi) {
    if(self==owner.input)owner={};
    o_deselect(self,event,mi);
}
int32_t d_key(void* self,void* event,const void* mi) {
    std::wstring before;
    Caret caret{-1,-1};
    int key=0;
    bool observe=false;
    hooks::guarded("NameInput.BeforeKey",[&]{
        if(!event||self!=owner.input||!ui::prefs::speech_enabled()||!unity::active_in_hierarchy(self)||!kField.is(self))return;
        key=ref::call<int32_t>(mCode,event);
        if(!observed_key(key))return;
        before=ref::rd_str_bounded(self,fText,max_name_length);
        if(key==up||key==down) {observe=true;return;}
        if(before.empty())return;
        caret={ref::rd<int32_t>(self,fAnchor),ref::rd<int32_t>(self,fFocus)};
        observe=true;
    });
    if(observe&&(key==up||key==down)) {
        hooks::guarded("NameInput.ReadName",[&]{
            if(before==L" ")ffpr::say(T(L"space"),true);
            else if(!before.empty())ffpr::say(before,true);
        });
        return 0; // InputField.EditState.Continue, with the original caret and selection.
    }
    const auto result=o_key(self,event,mi);
    hooks::guarded("NameInput.AfterKey",[&]{
        if(!observe||self!=owner.input)return;
        const Caret current{ref::rd<int32_t>(self,fAnchor),ref::rd<int32_t>(self,fFocus)};
        auto spoken=echo(before,ref::rd_str_bounded(self,fText,max_name_length),caret,current,key);
        if(spoken==L" ")spoken=T(L"space");
        if(!spoken.empty())ffpr::say(spoken,true);
    });
    return result;
}
int install() {
    events::on(events::Kind::SceneLoaded,[]{owner={};});
    events::on(events::Kind::TitleScreen,[]{owner={};});
    int count=hooks::attach(mOpen,&d_open,&o_open)?1:0;
    count+=hooks::attach(mOpenRename,&d_open_rename,&o_open_rename)?1:0;
    count+=hooks::attach(mKey,&d_key,&o_key)?1:0;
    return count+(hooks::attach(mDeselect,&d_deselect,&o_deselect)?1:0);
}
core::Install s_install{"UI.NameInput",&install,117};
}

std::wstring opening_line(void* popup, std::wstring description)
{
    // DefaultText can feed either the editable value or a placeholder.
    // The active InputField's actual text is the authority after native Open.
    auto* input = owner.input;
    if (popup != owner.popup || !input || !unity::active_in_hierarchy(input) || !kField.is(input)) return description;
    auto name = ref::rd_str_bounded(input, fText, max_name_length);
    if (name.empty()) return description;
    if (name == L" ") name = T(L"space");
    if (description.empty()) return name;
    const bool punctuation = std::wstring_view(L".!?。！？").find(description.back()) != std::wstring_view::npos;
    return description + (punctuation ? L" " : L". ") + name;
}

void popup_closed(void* popup) { if (popup == owner.popup) owner = {}; }
}
