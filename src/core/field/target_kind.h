#pragma once
// Preserve what the selected row means when a manual object and a map exit
// overlap. Unlocking the door and reaching its interaction approach are separate.
#include "field_internal.h"
#include "field_api.h"

namespace field {
inline TargetKind navigation_target_kind(Kind kind,Category category,bool aerial=false,bool vehicle_pad=false){
    if(aerial)return TargetKind::AirshipTransition;
    if(category==Category::Objects)return TargetKind::Interact;
    // Reviewed boss and vehicle contacts still require a manual interaction
    // from an adjacent tile, independently of their browsing category.
    if(kind==Kind::Event&&(category==Category::NPCs||category==Category::Vehicles))return TargetKind::Interact;
    switch(kind){
    case Kind::NPC:case Kind::TreasureChest:return TargetKind::Interact;
    case Kind::MapExit:return vehicle_pad ? TargetKind::Infer : TargetKind::Transition;
    case Kind::Vehicle:case Kind::SavePoint:return TargetKind::Spot;
    case Kind::Landmark:return TargetKind::GroundSpot;
    // Automatic events retain native inference for step-on warps and pads.
    default:return TargetKind::Infer;
    }
}
}
