// The original bridge routines commit the active phase into B2's local bank.
// Read the two relevant scalars from existing storage on the field owner.
#include "sealed_gate_bridges.h"
#include "sealed_gate_chests.h"
#include "../../core/field/field_api.h"
#include "../../core/frame.h"
#include "../../core/refs.h"
#include "../../core/system/system.h"
#include "../../core/unity.h"
namespace ffpr::ff6::story {
namespace {
ref::Class kBridgeStorage{"Last.Interpreter","DataStorage",game::kFF6};
ref::Field fBridgeLocals{kBridgeStorage,"map"};
}
bool sealed_bridge_phase(int& mode,int& phase) {
    // Deserialize restores the one active map bank without assigning the
    // interpreter's map ID. First field initialization preserves that bank.
    // Bind observations to the ready field that owns the bridge routines.
    if(!frame::on_main_thread()||!system::is_field_navigation_ready()||system::input_transition_blocked()||
        field::current_map_id()!=sealed_gate::bridge_room||fBridgeLocals.get()<0)return false;
    void* storage=il2cpp::read_static_ptr(kBridgeStorage.get(),"instance");
    if(!kBridgeStorage.is(storage))return false;
    void* values=ref::rd<void*>(storage,fBridgeLocals);
    if(unity::array_length(values)!=8)return false;
    mode=unity::array_value<int32_t>(values,1);
    if(mode!=1&&mode!=2)return false;
    phase=unity::array_value<int32_t>(values,mode==1?2:3);
    return phase==0||phase==1;
}
}
