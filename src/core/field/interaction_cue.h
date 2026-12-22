#pragma once

#include "route_progress.h"

namespace field::interaction_cue {
// The route speaks the action for this exact manual contact at its endpoint.
void note_route_prompt(int map_id, const route_progress::InteractionTarget& target);
}
