#pragma once
#include "../game.h"

namespace field::terrain {
// The two games use separate native namespaces for world foot attributes,
// local areas and battle backdrops. Zero or an unreviewed ID stays unknown.
const wchar_t* world_label(game::Id title, int map_id, int foot);
const wchar_t* local_label(game::Id title, int map_id, int area);
const wchar_t* battle_label(game::Id title, int background);
}
