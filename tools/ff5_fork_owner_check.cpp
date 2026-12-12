// check-sources: field/map_state_program.cpp field/baked_map.cpp field/baked_router.cpp json.cpp text.cpp ../games/ff5/library_model.cpp ../games/ff5/catapult_model.cpp ../games/ff5/stone_model.cpp ../games/ff5/book_model.cpp ../games/ff5/pyramid_model.cpp ../games/ff5/jachol_model.cpp ../games/ff5/mechanics_model.cpp
#define FFPR_LIBRARY_OWNER_MAIN retained_fork_library_owner_main
#include "ff5_library_owner_check.cpp"
namespace fork_owner {
void scene(int map,field::baked_route::Cell at,std::initializer_list<int> bits){owner::flags(bits);fixture::storage.map_id=map;owner::native_scene(map);owner::position=at;}
}
int main()
{
    if (retained_fork_library_owner_main()) return 1;
    using namespace owner;
    using fork_owner::scene;
    const auto maps = fixture::read("data/ff5/maps.bin");
    if (!field::baked::load(maps.data(), maps.size())) return 2;
    ff5::library::stop(false);
    ready = nav_guidance = other_guidance = true;
    const auto before = routes;
    const auto check_puzzle_key = [] {
        check(!queries::is("GameModule.HasPuzzleGuide"), "Fork Tower has no puzzle guide");
        actions::run("GameModule.PuzzleGuide");
        drain();
        check(!queries::is("GameModule.PuzzleGuideActive"), "the puzzle key leaves Fork Tower guidance inactive");
    };
    scene(443, {1,13,22}, {142});
    check_puzzle_key();
    scene(443, {1,13,13}, {142,143});
    check_puzzle_key();
    scene(444, {2,19,46}, {142,143,228,229,231,232,234,236,237,239});
    check_puzzle_key();
    scene(453, {2,27,46}, {142,143,144,228,229,231,232,234,236,237,239});
    check_puzzle_key();
    // The separate Fork Tower route check exercises the retained Storyline legs.
    check(routes == before && fixture::wrong_owner == 0, "the puzzle key starts no route or off-thread native work");
    std::printf("Fork Tower puzzle key: %d total cases, %d failures\n", cases, fixture::failures);
    return fixture::failures ? 1 : 0;
}
