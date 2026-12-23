#pragma once
#include "story_model.h"
namespace ffpr::ff6::story {
Plan sealed_gate_bridge_plan(const Snapshot&,const json::Value& guide);
Plan sealed_gate_chest_plan(const Snapshot&, int chest, bool revisit = false);
Plan sealed_gate_exit_plan(const Snapshot&, int exit);
}
