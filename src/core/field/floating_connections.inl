// Included after edges_of by baked_nav.cpp. Original mod graph facts only.
// Data prepares a conservative union of every baked interior transfer; no flag,
// collision, NPC or route is discarded while building this over-approximation.
// It can prove a world-to-interior detour redundant, never prove a new route.
struct FloatingConnection {
    bool unknown=false;
    std::vector<Cell> returns;
    std::vector<int> rooms;
};
struct FloatingConnections {
    const baked::Submap* world=nullptr;
    std::unordered_map<int,FloatingConnection> rooms;
};
std::array<const FloatingConnections*,2> g_floating_connections{}; // process-lifetime bake facts, immutable after Data readiness

std::unique_ptr<const FloatingConnections> prepare_world_connections(int map_id) {
    const auto* world=baked::submap_by_map_id(map_id);
    const int count=baked::submap_count();
    if(!world||!world->world||count<=0||count>4096)return {};
    auto prepared=std::make_unique<FloatingConnections>();prepared->world=world;
    for(const auto& entry:edges_of(baked::grids(*world),map_id)) {
        const auto* root=baked::submap_by_map_id(entry.dest_map_id);
        if(!root||root->world)continue;
        const int root_index=baked::submap_index(root);
        if(root_index<0||root_index>=count||prepared->rooms.contains(root_index))continue;
        FloatingConnection facts;
        std::vector<uint8_t> seen(static_cast<size_t>(count));seen[static_cast<size_t>(root_index)]=1;
        std::vector<int> pending{root_index};
        for(size_t next=0;next<pending.size()&&!facts.unknown;++next) {
            const auto* room=baked::submap_at(pending[next]);
            if(!room){facts.unknown=true;break;}
            for(const auto& edge:edges_of(baked::grids(*room),room->first_map_id)) {
                const auto* destination=baked::submap_by_map_id(edge.dest_map_id);
                if(!destination){facts.unknown=true;break;}
                if(destination->world) {
                    if(destination!=world){facts.unknown=true;break;}
                    bool found=false;
                    // Include every matching PointIn, even a dormant variant.
                    // This union is deliberately broader than point_in's
                    // current native-group selection. Unknown never prunes.
                    for(const auto& point:baked::grids(*destination).objects) {
                        if(point.type!=baked::ObjType::PointIn||
                           (edge.dest_point>0&&point.a!=edge.dest_point))continue;
                        found=true;const Cell cell{1,point.tx,point.ty};
                        if(std::find(facts.returns.begin(),facts.returns.end(),cell)==facts.returns.end())facts.returns.push_back(cell);
                    }
                    if(!found){facts.unknown=true;break;}
                    continue;
                }
                const int index=baked::submap_index(destination);
                if(index<0||index>=count){facts.unknown=true;break;}
                if(seen[static_cast<size_t>(index)])continue;
                // The supported game's complete interior graph is smaller
                // than the existing400-state route bound. Do not silently
                // truncate an unexpected larger closure and certify it.
                if(pending.size()>=400){facts.unknown=true;break;}
                seen[static_cast<size_t>(index)]=1;pending.push_back(index);
            }
        }
        if(!facts.unknown) {
            std::sort(pending.begin(),pending.end());
            facts.rooms=std::move(pending);
        }
        prepared->rooms.emplace(root_index,std::move(facts));
    }
    return prepared;
}

void prepare_floating_connections() try {
    if(baked::game_number()==3||baked::game_number()==6)g_floating_connections[0]=prepare_world_connections(1).release();
    if(baked::game_number()==6)g_floating_connections[1]=prepare_world_connections(2).release();
} catch(...) {
    // This optional static proof must never hold navigation readiness hostage.
    // The established full graph remains the safe fallback on preparation fault.
    g_floating_connections={};
    LOGF("[BakedNav] fixed-world connection proof unavailable; full graph retained");
}

bool floating_connection_dominated(const baked::Submap& room,const baked::Submap& goal,
                                   const baked_route::Reach& initial,int entered_cost) {
    if(!initial.submap||entered_cost<0||entered_cost>=INT_MAX-1)return false;
    const int map=initial.submap->first_map_id;
    if(map<1||map>static_cast<int>(g_floating_connections.size()))return false;
    const auto& connections=g_floating_connections[static_cast<size_t>(map-1)];
    if(!connections||connections->world!=initial.submap)return false;
    const auto found=connections->rooms.find(baked::submap_index(&room));
    if(found==connections->rooms.end()||found->second.unknown)return false;
    if(!goal.world&&std::binary_search(found->second.rooms.begin(),found->second.rooms.end(),baked::submap_index(&goal)))return false;
    // Every return needs at least one further transition (+1), regardless of
    // the interior's gates, walking distance, trap choices or NPC policy.
    const int earliest_return=entered_cost+1;
    for(const auto& cell:found->second.returns) {
        const int prior=initial.distance(cell);
        if(prior<0||prior>earliest_return)return false;
    }
    return true;
}
