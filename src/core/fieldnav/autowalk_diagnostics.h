#pragma once

namespace unity { struct Vec2; }
namespace field::baked_route { struct Cell; }

namespace ffpr::fieldnav::autowalk::diagnostics {
// Existing native owners provide copied values at the input and map boundaries.
void native_input(unity::Vec2 axis);
void departing(int map, const field::baked_route::Cell* at);
void landed(int map);
}
