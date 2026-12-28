// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Replay the soldier-only timed tour through the production model and planner.
#define FFPR_GERAD_FIXTURE_ONLY
#include "gerad_route_check.cpp"

namespace {
using namespace gerad_fixture;
constexpr int soldiers[][3] = {
    {230,165,24},{231,165,25},{232,166,44},{233,166,45},
    {234,166,46},{235,166,47},{236,168,15},{237,168,14},
    {238,168,13},{239,168,11},{240,168,10},{241,170,1},
    {242,173,9},{243,173,7},{244,174,8},{245,178,20},
    {246,178,19},{247,178,18},{248,178,17},{249,178,15},
    {250,168,12},{251,169,4},{252,179,9},{253,165,26},
};
size_t legs = 0, walk_steps = 0;

std::optional<std::pair<int,int>> follow(map_state::Flags& flags, Cell& at)
{
    for (int transfer = 0; transfer < 24; ++transfer) {
        context(flags);
        RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
        snapshot.map_id = flags.current_map_id;
        snapshot.submap = baked::submap_by_map_id(snapshot.map_id);
        snapshot.layer = at.layer;
        snapshot.position = world_of_cell(*snapshot.submap,at);
        snapshot.locale = L"en";
        snapshot.vehicle = {true,1,baked::transport(1)->type,{}};
        snapshot.vehicle_shortcuts = false;
        obstacles(snapshot);
        ffpr::ff6::story::Snapshot tour;
        tour.flags = flags;
        tour.map = snapshot.map_id;
        tour.player = at;
        tour.locale = L"en";
        tour.palace_tour_timer = true;
        Planned result;
        bool finished = false;
        std::thread worker([&] {
            auto guide = ffpr::ff6::story::plan(tour);
            finished = guide.finished;
            if (!guide.supported || guide.finished || guide.targets.empty()) return;
            snapshot.candidates = std::move(guide.targets);
            result = plan_snapshot(snapshot);
        });
        worker.join();
        if (finished) return {};
        if (!result.path.success || result.path.required_trap || result.path.npc_approach) {
            std::printf("No soldier route from map %d (%d,%d,L%d)\n",snapshot.map_id,at.x,at.y,at.layer);
            return {};
        }
        ++legs;
        for (const auto& phase : result.path.walk_phases) {
            if (!phase.cells.empty()) walk_steps += phase.cells.size() - 1;
        }
        if (!result.path.next_map_id) {
            for (const auto& phase : result.path.walk_phases)
                if (!phase.cells.empty()) at = phase.cells.back();
            return std::pair{result.goal.map_id,result.goal.entity_id};
        }
        if (!result.pending.incoming_transition) return {};
        flags.current_map_id = result.pending.incoming_transition->destination;
        at = result.pending.incoming_transition->arrival;
        flags.local.fill(0);
    }
    return {};
}
}

int main()
{
    const auto read = [](const char* name) {
        std::ifstream file(name,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(file),{});
    };
    const auto bytes = read("data/ff6/maps.bin");
    if (!baked::load(bytes.data(),bytes.size()) ||
        !json::parse(read("data/ff6/mapstate.json"),fixture::records) ||
        !json::parse(read("data/ff6/puzzles.json"),fixture::guide_recipes)) return 2;
    fixture::game_id = game::Id::FF6;
    g_loaded = g_prepared = true;
    auto flags = floating_fixture::flags();
    flags.scenario.fill(0);
    for (const int receipt : {226,227,228,229}) flags.scenario[receipt]=1;
    flags.current_map_id = 176;
    Cell at{1,11,13};
    size_t met = 0;
    for (; met < std::size(soldiers); ++met) {
        const auto goal = follow(flags,at);
        if (!goal) break;
        const auto* soldier = std::find_if(std::begin(soldiers),std::end(soldiers),
            [&goal](const auto& row) { return goal->first==row[1]&&goal->second==row[2]; });
        if (soldier==std::end(soldiers) || flags.scenario[(*soldier)[0]]!=0) break;
        flags.scenario[(*soldier)[0]] = 1;
        std::printf("Soldier receipt %d at map %d actor %d\n",(*soldier)[0],goal->first,goal->second);
    }
    expect(met==std::size(soldiers),"one tour reaches all 24 distinct, still-unvisited soldier contacts");
    ffpr::ff6::story::Snapshot completed;
    completed.flags=flags;
    completed.map=flags.current_map_id;
    completed.player=at;
    completed.locale=L"en";
    completed.palace_tour_timer=true;
    const auto ending=ffpr::ff6::story::plan(completed);
    expect(ending.finished&&ending.targets.empty(),"the completed tour has no extra route target");
    expect(fixture::wrong_owner==0,"the production planner performs no native reads on its worker");
    std::printf("Palace tour: %zu soldiers, %zu route legs, %zu walking steps, %d failures\n",
                met,legs,walk_steps,gerad_fixture::failures);
    return gerad_fixture::failures ? 1 : 0;
}
