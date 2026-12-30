// Current-floor native receipts choose the next real control. Departing a floor
// can clear its puzzle bits,so an old missing bit never sends the player back
// through an already completed floor. All work uses owned data on Navigation.
#include "../../core/field/guidance_text.h"
#include "pyramid_model.h"
#include "../../core/field/pyramid_routes.h"
#include "../../core/modtext.h"
#include <cmath>
namespace ff5::pyramid {
using namespace field::pyramid_routes;
bool supported(int map){return in_pyramid(map);}

namespace {
library::Plan chest_plan(const Snapshot& s)
{
    using field::baked_route::Cell;
    library::Plan out;
    out.map = s.map;
    out.supported = true;
    auto chest = *s.chest;
    const int receipt = timed_chest_receipt(chest.entity_id);
    if (s.flags.treasure[receipt] == 1) {
        out.finished = true;
        return out;
    }
    if (!s.flags.treasure[receipt] || s.player.layer != 1) {
        out.unknown = true;
        out.note = T(L"Navigation data is loading");
        return out;
    }

    const bool center = chest.entity_id == 88;
    const bool west = center ? s.player.x <= 12 : chest.entity_id == 84;
    const Cell west_hold{1,11,13}, east_hold{1,13,13};
    const Cell hold = west ? west_hold : east_hold;
    const Cell stance = center ? Cell{1,12,11} : Cell{1,chest.cell.x,12};
    const bool on_hold = s.player == west_hold || s.player == east_hold;
    const bool on_center_lane = s.player.x == 12 && s.player.y >= 11 && s.player.y <= 13;
    // Lower arrivals reach a hold in phase 1. The side wings open in phase
    // 0 and leave a stable standing tile beside each chest. The center
    // opening and the crossing between holds are available in phase 1.
    int phase = -1;
    Cell waypoint = hold;
    bool approach_chest = false;
    if (s.player == stance && !center) {
        approach_chest = true;
    } else if (on_center_lane || on_hold) {
        approach_chest = center || s.player == hold;
        phase = center || !approach_chest ? 1 : 0;
    } else if (s.player.y >= 14) {
        const Cell lower{1,hold.x,15};
        if (s.player.y >= 15 && s.player != lower) waypoint = lower;
        else phase = 1;
    } else {
        const bool from_west = s.player.x < 12;
        const Cell upper{1,from_west ? 10 : 14,10};
        if (s.player.y <= 10 && s.player != upper) waypoint = upper;
        else {
            approach_chest = !center && from_west == west;
            waypoint = from_west ? west_hold : east_hold;
            phase = 0;
        }
    }
    if (phase >= 0 && (!s.phase_fresh || s.flags.area[0] != phase)) {
        out.note = T(L"Wait for the floor to change.");
        return out;
    }
    if (!approach_chest) {
        chest = {};
        chest.map_id = timed_floor;
        chest.cell = waypoint;
    } else {
        chest.examine = true;
        chest.object_type = int(field::baked::ObjType::TreasureBox);
    }
    chest.avoid_other_events = true;
    out.targets.push_back({std::move(chest), approach_chest ? field::TargetKind::Interact : field::TargetKind::Spot,
        {}});
    out.floor_phase = phase;
    return out;
}
}

library::Plan plan(const Snapshot& s,const json::Value& puzzles){
 modtext::LocaleScope locale(s.locale);library::Plan out;out.map=s.map;out.supported=supported(s.map);
 if(!out.supported||(s.cancelled&&s.cancelled()))return out;
 if(s.map==timed_floor&&s.chest&&timed_chest(s.chest->map_id,s.chest->entity_id,s.chest->cell))return chest_plan(s);
 const bool sliding=s.map==timed_floor&&s.chest&&sliding_chest(s.chest->map_id,s.chest->entity_id,s.chest->cell);
 const auto* guide=puzzles.get(L"pyramid_guide");const auto* targets=guide?guide->get(L"targets"):nullptr;
 if(!targets||targets->obj.size()>48){out.unknown=true;return out;}
 const auto uncertain=[&](){out.unknown=true;out.targets.clear();out.floor_phase=-1;out.note=T(L"Story guidance is waiting for current game state.");};
 const auto bit=[&](int i)->std::optional<int>{return s.flags.scenario[size_t(i)];};
 const auto add=[&](const wchar_t* key){
  if(out.unknown)return;
  const auto* row=targets->get(key);if(!row||out.targets.size()>=4){uncertain();return;}
  const auto integer=[&](const wchar_t* k,int lo,int hi,bool optional=false){const auto* v=row->get(k);return !v?optional:v->type==json::Value::Type::Number&&std::isfinite(v->n)&&v->n>=lo&&v->n<=hi&&v->n==int(v->n);};
  if(!integer(L"map",410,426)||!integer(L"entity",-1,32767,true)||!integer(L"layer",0,2)||!integer(L"x",-32768,32767)||!integer(L"y",-32768,32767)){uncertain();return;}
  const auto num=[&](const wchar_t* k,int fallback=0){const auto* v=row->get(k);return v?int(v->n):fallback;};
  const auto str=[&](const wchar_t* k){const auto* v=row->get(k);return v?v->s:std::wstring();};
  field::baked_nav::GuideTarget t;t.goal.map_id=num(L"map");t.goal.entity_id=num(L"entity",-1);t.goal.raw_name=str(L"raw");t.goal.cell={num(L"layer",1),num(L"x"),num(L"y")};
  const auto* sm=field::baked::submap_by_map_id(t.goal.map_id);if(!sm||sm->world||str(L"text").empty()||str(L"text").size()>256){uncertain();return;}
  if(t.goal.entity_id>=0){int found=0;for(const auto& o:field::baked::grids(*sm).objects){if(o.type!=field::baked::ObjType::Entity&&o.type!=field::baked::ObjType::NPC&&o.type!=field::baked::ObjType::Event)continue;
    if(o.entity_id()==t.goal.entity_id&&field::baked::str(o.group)==str(L"group")&&field::baked::object_identifier(o)==t.goal.raw_name&&o.layer==t.goal.cell.layer&&o.tx==t.goal.cell.x&&o.ty==t.goal.cell.y)++found;}if(found!=1){uncertain();return;}
  }else if(!field::baked::walkable(field::baked::grids(*sm),t.goal.cell.layer,t.goal.cell.x,t.goal.cell.y,true)){uncertain();return;}
  t.goal.avoid_other_events=true;t.goal.allow_scripted_crossings=true;t.kind=t.goal.entity_id<0?field::TargetKind::Spot:str(L"kind")==L"interact"?field::TargetKind::Interact:field::TargetKind::Spot;t.instruction=T(field::guidance_text::instruction(str(L"text"),t.kind==field::TargetKind::Interact));out.targets.push_back(std::move(t));
 };
 if(!sliding){if(!bit(137)){uncertain();return out;}if(bit(137)==1){out.finished=true;return out;}}
 if(s.map==410){if(!bit(136)){uncertain();return out;}add(bit(136)==0?L"entrance":L"first_floor");return out;}
 if(s.map>=411&&s.map<=414){
  if(s.map==411){for(int i:{378,379,380,387})if(!bit(i)){uncertain();return out;}
   // The coffin alcove returns through the real middle corridor,not through
   // its coffin or a guessed direct connection to the needle gallery.
   if(s.player.x>=13&&s.player.x<=19&&s.player.y>=14&&s.player.y<=16){add(L"coffin_exit");return out;}
   if(s.player.x>=13&&s.player.y<=20&&bit(387)==0){add(L"quicksand_stop");return out;}
   if(bit(378)==0)add(L"needle_left");else if(bit(379)==1)add(L"needle_middle_off");else if(bit(380)==0)add(L"needle_right");else add(L"snake_room");
  }else if(s.map==412)add(L"return_basement");else if(s.map==413){
   if(!s.corridor_hidden[0]){uncertain();return out;}
   if(!*s.corridor_hidden[0])add(L"corridor_start");else{add(L"return_middle_a");
    for(size_t i=1;i<3;++i){if(!s.corridor_hidden[i]){uncertain();return out;}if(!*s.corridor_hidden[i])add(i==1?L"corridor_enemy_a":L"corridor_enemy_b");}}
  }else add(L"return_coffin");return out;
 }
 if(s.map==415){
  for(int i:{384,381,382,383,385,386})if(!bit(i)){uncertain();return out;}
  if(bit(384)==0){add(L"snake_start");return out;}
  if(bit(382)==0)add(L"snake_middle");else if(bit(381)==0)add(L"snake_left");else if(bit(383)==0)add(L"snake_right");else add(L"third_floor");
  if(bit(385)==0)add(L"snake_enemy_a");if(bit(386)==0)add(L"snake_enemy_b");return out;
 }
 if(s.map==416){add(L"fourth_floor");return out;}
 if(s.map==417){if(!bit(436)||!bit(325)){uncertain();return out;}add(bit(436)==0?L"coffin":bit(325)==0?L"coffin_enemy":L"fifth_floor");return out;}
 if(s.map==fifth_floor&&in_fall_pocket(s.player)){if(!bit(fall_door_flag)){uncertain();return out;}add(bit(fall_door_flag)==0?L"fifth_door":L"fifth_door_close");return out;}
 if(s.map==418||s.map==419||s.map==420){add(L"sixth_floor");return out;}
 if(s.map==421){
  for(int i:{390,391,392})if(!bit(i)){uncertain();return out;}
  // Returning from the side room resets all three bits on native entry.
  // The first switch is then across a real fall;the second is reachable on
  // this platform and opens the safe onward route without a mandatory fall.
  if(bit(390)==0&&bit(391)==0&&s.player.x>=12&&s.player.y<=12){add(L"sand_second");return out;}
  if(bit(390)==0&&bit(391)==1){
   if(bit(392)==0){if(!s.last_sand_switch_hidden){uncertain();return out;}add(*s.last_sand_switch_hidden?L"seventh_floor":L"sand_third");}
   else add(L"seventh_floor");return out;
  }
  if(bit(390)==0)add(L"sand_first");else if(bit(391)==0)add(L"sand_second");else if(bit(392)==0){
   // Native live operation hides the third fall only after392;the reloaded
   // initializer instead reuses391. The actual hidden control distinguishes
   // those two valid native states without changing the native behavior.
   if(!s.last_sand_switch_hidden){uncertain();return out;}
   add(*s.last_sand_switch_hidden?L"seventh_floor":L"sand_third");
  }else add(L"seventh_floor");return out;
 }
 if(s.map==422){if(!bit(388)){uncertain();return out;}add(bit(388)==0?L"wall_passage":L"return_sixth_east");return out;}
 if(s.map==423){add(L"eighth_floor");return out;}
 if(s.map==424){
  // A chest across the slide room uses the same timed crossing as the
  // tablet route, but chooses the upper wing that leads to that chest.
  const bool west=!sliding||s.chest->cell.x<12;
  if(sliding&&sliding_chest_wing(s.player,s.chest->cell)){
   out.targets.push_back({*s.chest,field::TargetKind::Interact,{}});return out;
  }
  const auto phase=s.flags.area[0];if(!phase||(*phase!=0&&*phase!=1)){uncertain();return out;}
  const bool left=s.player.x<=12;
  // Only the western return room has a no-slide approach to the tablet.
  // A player arriving from its eastern entrance comes back here,then uses
  // the same invariant holds in reverse before crossing to the west.
  if(!sliding&&s.player.y<=10&&left){add(L"upper_exit_left");return out;}
  const field::baked_route::Cell upper{1,left?10:14,10};
  if(s.player.y<=10&&s.player!=upper){add(left?L"safe_north_left":L"safe_north_right");return out;}
  // A battle can return the party halfway along the north-side crossing.
  // Resume toward the safe ledge in that same phase, rather than sending
  // the player back through cells that are pits in the opposite phase.
  if(s.player.y<=12&&s.player.x!=12){
   if(*phase!=0||!s.phase_fresh){out.note=T(L"Wait for the floor to change.");return out;}
   add(left==west?(left?L"safe_north_left":L"safe_north_right"):
                  (left?L"safe_hold_left":L"safe_hold_right"));out.floor_phase=0;return out;
  }
  const bool hold=s.player.y==13&&(s.player.x==11||s.player.x==13);
  const bool on_upper=s.player==upper;
  const int needed=(on_upper||(hold&&left==west))?0:1;
  if(*phase!=needed||!s.phase_fresh){out.note=T(L"Wait for the floor to change.");return out;}
  if(hold&&left==west)add(left?L"safe_north_left":L"safe_north_right");
  else if(hold)add(left?L"safe_hold_right":L"safe_hold_left");
  else add(left?L"safe_hold_left":L"safe_hold_right");
  out.floor_phase=needed;return out;
 }
 if(s.map==425&&s.player.x>=13){add(L"return_eighth_right");return out;}
 if(s.map==425||s.map==426)add(L"tablet");return out;
}
}
