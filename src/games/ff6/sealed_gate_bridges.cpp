// The original bridge routines commit the active phase into B2's local bank.
// Read the two relevant scalars from existing storage on the field owner.
#include "sealed_gate_bridges.h"
#include "../../core/frame.h"
#include "../../core/refs.h"
#include "../../core/unity.h"
namespace ffpr::ff6::story {
namespace {
ref::Class kBridgeStorage{"Last.Interpreter","DataStorage",game::kFF6};
ref::Field fBridgeMap{kBridgeStorage,"<currentMapId>k__BackingField"},fBridgeLocals{kBridgeStorage,"map"};
}
bool sealed_bridge_phase(int& mode,int& phase) {
    if(!frame::on_main_thread()||fBridgeMap.get()<0||fBridgeLocals.get()<0)return false;
    void* storage=il2cpp::read_static_ptr(kBridgeStorage.get(),"instance");
    if(!kBridgeStorage.is(storage)||ref::rd<int32_t>(storage,fBridgeMap)!=407)return false;
    void* values=ref::rd<void*>(storage,fBridgeLocals);
    if(unity::array_length(values)!=8)return false;
    mode=unity::array_value<int32_t>(values,1);
    if(mode!=1&&mode!=2)return false;
    phase=unity::array_value<int32_t>(values,mode==1?2:3);
    return phase==0||phase==1;
}
}
