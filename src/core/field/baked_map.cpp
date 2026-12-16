// The baked-map reader: see baked_map.h and tools/bake_maps.py (the format).
#include <windows.h>
#include <cstring>
#include <map>
#include <unordered_map>
#include "baked_map.h"
#include "event_semantics.h"
#include "ff5_merged_world_contacts.h"

namespace field::baked {
namespace {

#pragma pack(push, 1)
struct Header {
    char magic[8];
    uint32_t version;
    uint8_t game;
    uint8_t pad[3];
    uint32_t strings_off, strings_count;
    uint32_t submaps_off, submap_count;
    uint32_t maps_off, map_count;
    uint32_t transport_off, transport_count;
    uint32_t tgroup_off, tgroup_count;
    uint32_t lgroup_off, lgroup_count;
};
struct SubmapRec {
    uint32_t name;
    int32_t first_map_id;
    uint16_t width, height;
    uint8_t flags, layer_mask, transport_layers, pad;
    uint32_t collision_off[3];
    uint32_t passage_off[3];
    uint32_t attribute_off;
    uint32_t transport_off;
    uint32_t objects_off;
    uint32_t object_count;
};
struct MapRec { int32_t map_id; uint32_t submap; };
struct TransportRec { int32_t id, group, landing_group, type; uint32_t message; };
struct GroupRec { int32_t id; uint32_t mask; };
struct ObjectRec {
    uint8_t type, layer;
    int16_t tx, ty;
    uint16_t tw, th;
    int32_t a, b, c, d;
    uint32_t name, group;
};
#pragma pack(pop)
static_assert(sizeof(Header) == 64, "header layout");
static_assert(sizeof(SubmapRec) == 56, "submap layout");
static_assert(sizeof(ObjectRec) == 34, "object layout");

const uint8_t* g_data = nullptr;
size_t g_size = 0;
const Header* g_header = nullptr;
std::vector<Submap>* g_submaps = nullptr;
std::unordered_map<int, int>* g_by_map_id = nullptr;        // map id -> submap index
std::map<std::wstring, int>* g_by_name = nullptr;
std::vector<TransportRow>* g_transport = nullptr;
std::unordered_map<int, uint32_t>* g_tgroups = nullptr;
std::unordered_map<int, uint32_t>* g_lgroups = nullptr;
std::unordered_map<int, Grids*>* g_grids = nullptr;          // submap index -> decoded
// FFIII world1 repeatedly asks for identical border/guard identities. Decode
// its immutable string table once on the existing Data owner, before readiness.
// The public value-returning interface and original decoder fallback persist.
std::vector<std::wstring>* g_strings = nullptr;

bool fits(uint32_t off, size_t bytes) { return off <= g_size && bytes <= g_size - off; }

template <typename T>
const T* at(uint32_t off, size_t count = 1)
{
    return fits(off, sizeof(T) * count) ? reinterpret_cast<const T*>(g_data + off) : nullptr;
}

std::wstring utf8_to_wide(const char* s, int len)
{
    if (len <= 0) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s, len, nullptr, 0);
    if (n <= 0) return {};
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s, len, out.data(), n);
    return out;
}

/// RLE (u16 run, u8 value)* -> `cells` of width*height bytes. False when truncated.
bool decode_rle(uint32_t off, size_t cells, std::vector<uint8_t>& out)
{
    out.assign(cells, 0);
    size_t filled = 0;
    uint32_t p = off;
    while (filled < cells) {
        if (!fits(p, 3)) return false;
        uint16_t run;
        std::memcpy(&run, g_data + p, 2);
        uint8_t v = g_data[p + 2];
        p += 3;
        if (run == 0) return false;
        size_t n = run;
        if (filled + n > cells) n = cells - filled;
        std::memset(out.data() + filled, v, n);
        filled += n;
    }
    return true;
}

} // namespace

bool load(const void* data, size_t size)
{
    if (!data || size < sizeof(Header)) return false;
    const Header* h = static_cast<const Header*>(data);
    if (std::memcmp(h->magic, "FFPRMAP1", 8) != 0 || (h->version != 1 && h->version != 2)) return false;
    g_data = static_cast<const uint8_t*>(data);
    g_size = size;
    g_header = h;
    g_strings = nullptr;

    const SubmapRec* subs = at<SubmapRec>(h->submaps_off, h->submap_count);
    const MapRec* maps = at<MapRec>(h->maps_off, h->map_count);
    const TransportRec* tr = at<TransportRec>(h->transport_off, h->transport_count);
    const GroupRec* tg = at<GroupRec>(h->tgroup_off, h->tgroup_count);
    const GroupRec* lg = at<GroupRec>(h->lgroup_off, h->lgroup_count);
    const uint32_t* strs = at<uint32_t>(h->strings_off, h->strings_count);
    if (!subs || !maps || !tr || !tg || !lg || !strs) {
        g_data = nullptr;
        g_header = nullptr;
        return false;
    }

    if(h->game==3) {
        auto* decoded=new std::vector<std::wstring>();decoded->reserve(h->strings_count);
        for(uint32_t i=0;i<h->strings_count;++i)decoded->push_back(str(i));
        g_strings=decoded;
    }

    g_submaps = new std::vector<Submap>();
    g_by_map_id = new std::unordered_map<int, int>();
    g_by_name = new std::map<std::wstring, int>();
    g_transport = new std::vector<TransportRow>();
    g_tgroups = new std::unordered_map<int, uint32_t>();
    g_lgroups = new std::unordered_map<int, uint32_t>();
    g_grids = new std::unordered_map<int, Grids*>();

    g_submaps->reserve(h->submap_count);
    for (uint32_t i = 0; i < h->submap_count; ++i) {
        const SubmapRec& r = subs[i];
        Submap s{};
        s.name = r.name;
        s.first_map_id = r.first_map_id;
        s.width = r.width;
        s.height = r.height;
        s.world = (r.flags & 1) != 0;
        s.loop_axes = (r.flags >> 1) & 3;
        s.layer_mask = r.layer_mask;
        s.transport_layers = r.transport_layers;
        for (int l = 0; l < 3; ++l) {
            s.collision_off[l] = r.collision_off[l];
            s.passage_off[l] = r.passage_off[l];
        }
        s.attribute_off = r.attribute_off;
        s.transport_off = r.transport_off;
        s.objects_off = r.objects_off;
        s.object_count = r.object_count;
        g_submaps->push_back(s);
        (*g_by_name)[str(r.name)] = static_cast<int>(i);
    }
    for (uint32_t i = 0; i < h->map_count; ++i)
        if (maps[i].submap < h->submap_count) (*g_by_map_id)[maps[i].map_id] = static_cast<int>(maps[i].submap);
    for (uint32_t i = 0; i < h->transport_count; ++i)
        g_transport->push_back(TransportRow{tr[i].id, tr[i].group, tr[i].landing_group, tr[i].type, tr[i].message});
    for (uint32_t i = 0; i < h->tgroup_count; ++i) (*g_tgroups)[tg[i].id] = tg[i].mask;
    for (uint32_t i = 0; i < h->lgroup_count; ++i) (*g_lgroups)[lg[i].id] = lg[i].mask;
    return true;
}

bool loaded() { return g_header != nullptr; }
int game_number() { return g_header ? g_header->game : 0; }

static bool ff3_airship_boulder(const Object& object) {
    // The Floating Continent's sc_e_0021 is a step event whose native
    // transportation selector accepts only Cid's airship (model 3).
    return game_number() == 3 && object.type == ObjType::Event &&
        object.entity_id() == 79 && object.a == 34 && object.b == 2;
}

std::wstring str(uint32_t index)
{
    if (!g_header || index >= g_header->strings_count) return {};
    if(g_strings)return (*g_strings)[index];
    const uint32_t* offs = at<uint32_t>(g_header->strings_off, g_header->strings_count);
    if (!offs) return {};
    uint32_t off = offs[index];
    if (off >= g_size) return {};
    const char* s = reinterpret_cast<const char*>(g_data + off);
    size_t max = g_size - off;
    size_t len = 0;
    while (len < max && s[len]) ++len;
    return utf8_to_wide(s, static_cast<int>(len));
}

const Submap* submap_by_map_id(int map_id)
{
    if (!g_by_map_id) return nullptr;
    auto it = g_by_map_id->find(map_id);
    return it == g_by_map_id->end() ? nullptr : &(*g_submaps)[static_cast<size_t>(it->second)];
}

const Submap* submap_by_name(const std::wstring& name)
{
    if (!g_by_name) return nullptr;
    auto it = g_by_name->find(name);
    return it == g_by_name->end() ? nullptr : &(*g_submaps)[static_cast<size_t>(it->second)];
}

const Submap* submap_at(int index)
{
    if (!g_submaps || index < 0 || index >= static_cast<int>(g_submaps->size())) return nullptr;
    return &(*g_submaps)[static_cast<size_t>(index)];
}

int submap_count() { return g_submaps ? static_cast<int>(g_submaps->size()) : 0; }

int submap_index(const Submap* s)
{
    if (!g_submaps || !s) return -1;
    return static_cast<int>(s - g_submaps->data());
}

std::wstring name_of(const Submap& s) { return str(s.name); }

const Grids& grids(const Submap& s)
{
    static Grids empty;
    int idx = submap_index(&s);
    if (idx < 0) return empty;
    auto it = g_grids->find(idx);
    if (it != g_grids->end()) return *it->second;

    Grids* g = new Grids();
    g->width = s.width;
    g->height = s.height;
    const size_t cells = static_cast<size_t>(s.width) * s.height;
    if (cells) {
        for (int l = 0; l < 3; ++l) {
            if (s.collision_off[l] && !decode_rle(s.collision_off[l], cells, g->collision[l])) g->collision[l].clear();
            if (g_header->version == 1)
                for (auto& value : g->collision[l]) value = value == 0 ? 15 : 0;
            if (s.passage_off[l] && !decode_rle(s.passage_off[l], cells, g->passage[l])) g->passage[l].clear();
        }
        if (s.attribute_off && !decode_rle(s.attribute_off, cells, g->attribute)) g->attribute.clear();
        if (s.transport_off && s.transport_layers) {
            uint32_t p = s.transport_off;
            for (int i = 0; i < s.transport_layers; ++i) {
                const uint32_t* len = at<uint32_t>(p);
                if (!len) break;
                std::vector<uint8_t> layer;
                if (!decode_rle(p + 4, cells, layer)) break;
                g->transport.push_back(std::move(layer));
                p += 4 + *len;
            }
        }
    }
    if (s.objects_off && s.object_count) {
        const ObjectRec* recs = at<ObjectRec>(s.objects_off, s.object_count);
        if (recs) {
            g->objects.reserve(s.object_count);
            for (uint32_t i = 0; i < s.object_count; ++i) {
                const ObjectRec& r = recs[i];
                Object o{};
                o.type = static_cast<ObjType>(r.type);
                o.layer = r.layer > 2 ? 1 : r.layer;
                o.tx = r.tx;
                o.ty = r.ty;
                o.tw = r.tw ? r.tw : 1;
                o.th = r.th ? r.th : 1;
                o.a = r.a;
                o.b = r.b;
                o.c = r.c;
                o.d = r.d;
                o.name = r.name;
                o.group = r.group;
                if(o.type!=ObjType::CurrentArea)g->objects_by_entity[o.entity_id()].push_back(g->objects.size());
                if(world_exit(o))g->world_exits[o.entity_id()].push_back(g->objects.size());
                if(o.type==ObjType::TransitionHelper)g->transition_helpers[o.entity_id()].push_back(g->objects.size());
                if (!s.world && o.type == ObjType::ToLayer && o.a >= 0 && o.a <= 2 && cells) {
                    if (g->layer_switches.empty()) g->layer_switches.resize(cells);
                    for (int y=std::max(0,int(o.ty));y<std::min(g->height,int(o.ty)+o.th);++y)
                        for (int x=std::max(0,int(o.tx));x<std::min(g->width,int(o.tx)+o.tw);++x) {
                            auto& layer=g->layer_switches[static_cast<size_t>(y)*g->width+x];
                            if (!layer) layer=static_cast<uint8_t>(o.a+1);
                        }
                }
                if (s.world && ((o.type == ObjType::TransportationEventAction && (o.a || o.b)) ||
                    (s.first_map_id == 1 && ff3_airship_boulder(o))))
                    for(int y=std::max(0,int(o.ty));y<std::min(g->height,int(o.ty)+o.th);++y)
                        for(int x=std::max(0,int(o.tx));x<std::min(g->width,int(o.tx)+o.tw);++x)
                            g->vehicle_pads[y*g->width+x].push_back(g->objects.size());
                g->objects.push_back(o);
            }
        }
    }
    g->entity_index_prepared=true;
    // These FFV contacts throw the party away from the contact. Reviewed
    // pipe transfers have exact graph arrivals, while pushbacks stay blocked.
    const auto has_current_crossing = [&](const Object& o) {
        const auto* crossing = world_exit_at(*g, o.entity_id(), object_identifier(o), o.tx, o.ty);
        return crossing && crossing->a == -1 && (crossing->d & kAutomaticCurrent);
    };
    const auto is_pushback = [&](const Object& o) {
        if (game_number() != 5 || o.type != ObjType::Event || o.b != 2) return false;
        switch (s.first_map_id) {
        case 48: return o.a == 1014 || o.a == 1015;
        case 54: return o.a == 1226 || o.a == 1227;
        case 112: return o.a == 1024 || o.a == 1025;
        case 261:
            if ((o.a == 1039 && o.entity_id() == 44) || (o.a == 1038 && o.entity_id() == 46))
                return !has_current_crossing(o);
            return o.a == 1038 || o.a == 1039;
        case 268: {
            if (o.a != 1040) return false;
            if (o.entity_id() != 15) return true;
            // The lower current returns the player to the elevator side
            // when entered from the south. Keep it closed unless the current
            // bake contains that exact terminal crossing.
            return !has_current_crossing(o);
        }
        case 476:
            // The main waterfall approach has one reviewed transfer to the
            // western bank. The other pushes retain their existing boundary.
            return (o.a == 2132 || o.a == 2136 || o.a == 2137) && !has_current_crossing(o);
        case 478:
            // Istory Falls currents carry the party to reviewed landings.
            // Let the route graph and timed-current guard own those contacts.
            return (o.a == 2340 || o.a == 2341) && !has_current_crossing(o);
        case 545: return o.a == 1074 || o.a == 1075;
        default: return false;
        }
    };
    // Step-on warps, pushbacks and trapdoors are walking boundaries.
    if (cells) {
        for (const Object& o : g->objects) {
            const bool pushback = is_pushback(o);
            if(pushback||o.type==ObjType::CurrentArea||(o.type==ObjType::Warp&&(o.d&kAutomaticCurrent))) {
                auto& current=g->currents[o.layer];if(current.empty())current.assign(cells,0);
                const int bits=pushback?32:o.type==ObjType::CurrentArea?o.a:16;
                if(bits==1||bits==2||bits==4||bits==8||bits==16||bits==32)
                    for(int y=std::max(0,int(o.ty));y<std::min(g->height,int(o.ty)+o.th);++y)
                        for(int x=std::max(0,int(o.tx));x<std::min(g->width,int(o.tx)+o.tw);++x)
                            current[static_cast<size_t>(y)*g->width+x]|=static_cast<uint8_t>(bits);
            }
            if(const int bits=transition_bits(o)) {
                auto& mask=g->transitions[s.world?0:o.layer];
                if(mask.empty())mask.assign(cells,0);
                for(int y=std::max(0,int(o.ty));y<std::min(g->height,int(o.ty)+o.th);++y)
                    for(int x=std::max(0,int(o.tx));x<std::min(g->width,int(o.tx)+o.tw);++x)
                        mask[static_cast<size_t>(y)*g->width+x]|=static_cast<uint8_t>(bits);
            }
            if (is_trap(o) && o.layer < 3) {
                // World routing projects every native object layer onto plane0,
                // just like transitions above. Live story/vehicle traps replace
                // this conservative mask through Request::live_traps.
                auto& traps = g->traps[s.world ? 0 : o.layer];
                if (traps.empty()) traps.assign(cells, 0);
                for (int y = o.ty; y < o.ty + o.th; ++y) for (int x = o.tx; x < o.tx + o.tw; ++x)
                    if (x >= 0 && y >= 0 && x < g->width && y < g->height)
                        traps[static_cast<size_t>(y) * g->width + x] = 1;
            }
            if (o.type != ObjType::Warp || (o.d&255) != 1) continue;
            if (g->hazard.empty()) g->hazard.assign(cells, 0);
            for (int y = o.ty; y < o.ty + o.th; ++y)
                for (int x = o.tx; x < o.tx + o.tw; ++x)
                    if (x >= 0 && y >= 0 && x < g->width && y < g->height)
                        g->hazard[static_cast<size_t>(y) * g->width + x] = 1;
        }
    }
    (*g_grids)[idx] = g;
    return *g;
}

bool vehicle_pad_accepts(const Object& object,int transportation_id) {
    if (ff3_airship_boulder(object)) return transportation_id == 3;
    if(object.type!=ObjType::TransportationEventAction || transportation_id<=0)return false;
    const auto& value=str(object.name);const auto end=value.find(L'|');
    if(end==std::wstring::npos)return false;
    if(end==0)return true;
    int id=0;bool digits=false,matched=false;
    for(size_t i=0;i<=end;++i) {
        const wchar_t c=i==end?L',':value[i];
        if(c>=L'0'&&c<=L'9') {if(id>1000000)return false;id=id*10+c-L'0';digits=true;}
        else if(c==L',' || c==L' ') {if(digits)matched|=id==transportation_id;id=0;digits=false;}
        else return false;
    }
    return matched;
}
bool transition_helper_at(const Grids& grid,int id,const std::wstring& raw,int x,int y) {
    const auto found=grid.transition_helpers.find(id);
    if(found==grid.transition_helpers.end())return false;
    for(size_t index:found->second) {
        const auto& object=grid.objects[index];
        if(object.contains(x,y)&&object_identifier(object)==raw)return true;
    }
    return false;
}
const Object* world_exit_at(const Grids& grid,int id,const std::wstring& raw,int x,int y,int destination) {
    const auto found=grid.world_exits.find(id);if(found==grid.world_exits.end())return nullptr;
    const Object* result=nullptr;
    for(size_t index:found->second) {
        const auto& object=grid.objects[index];
        if((destination&&object.a!=destination)||object_identifier(object)!=raw)continue;
        const bool moved_village = game_number() == 5 && object.a == ff5_merged_world::phantom_village &&
            raw == ff5_merged_world::village_identifier && ff5_merged_world::village_pose(id,x,y);
        if(!object.contains(x,y) && !moved_village)continue;
        if(result&&result->a!=object.a)return nullptr;
        result=&object;
    }
    return result;
}
bool branching_world_exit_at(const Grids& grid,int id,const std::wstring& raw,int x,int y)
{
    const auto found=grid.world_exits.find(id);
    if(found==grid.world_exits.end() || found->second.size()<2) return false;
    const Object* first=nullptr;
    bool branches=false;
    for(size_t index:found->second) {
        const auto& arc=grid.objects[index];
        if(!arc.contains(x,y)||object_identifier(arc)!=raw) continue;
        const auto* target=submap_by_map_id(arc.a);
        if(!target||!target->world||(arc.d&(kAutomaticCurrent|kConditionalSceneExit))||(arc.d&255)!=1) return false;
        if(first) {
            if(arc.group!=first->group||arc.layer!=first->layer||arc.tx!=first->tx||arc.ty!=first->ty||
               arc.tw!=first->tw||arc.th!=first->th) return false;
            branches|=arc.a!=first->a;
        } else first=&arc;
    }
    return branches;
}
bool in_bounds(const Grids& g, int x, int y) { return x >= 0 && y >= 0 && x < g.width && y < g.height; }

bool walkable(const Grids& g, int layer, int x, int y, bool /*passages*/)
{
    if (layer < 0 || layer > 2 || !in_bounds(g, x, y)) return false;
    const std::vector<uint8_t>& c = g.collision[layer];
    if (c.empty()) return false;
    const size_t i = static_cast<size_t>(y) * g.width + x;
    // Native hidden-passage IDs animate tile covers. They may overlap actual
    // walls (Damcyan Jail) and never override physical collision/raycast masks.
    return c[i] != 0;
}

bool is_passage(const Grids& g, int layer, int x, int y)
{
    if (layer < 0 || layer > 2 || !in_bounds(g, x, y) || g.passage[layer].empty()) return false;
    return g.passage[layer][static_cast<size_t>(y) * g.width + x] != 0;
}

bool vehicle_open(const Grids& g, int group, int x, int y)
{
    if (group < 1 || group > static_cast<int>(g.transport.size()) || !in_bounds(g, x, y)) return false;
    return g.transport[static_cast<size_t>(group - 1)][static_cast<size_t>(y) * g.width + x] == 0;
}

bool is_trap(const Object& object)
{
    if (!((object.type == ObjType::Warp && object.d == 1) ||
          ((object.type == ObjType::Event || object.type == ObjType::RandomEvent) && (object.a || object.b)))) return false;
    return event_semantics::trap_identifier(str(object.name));
}
std::wstring object_identifier(const Object& object) {
    auto name=str(object.name);
    if(object.type==ObjType::TransportationEventAction)if(const auto at=name.find(L'|');at!=name.npos)name.erase(0,at+1);
    return name;
}

int attribute(const Grids& g, int x, int y)
{
    if (g.attribute.empty() || !in_bounds(g, x, y)) return 0;
    return g.attribute[static_cast<size_t>(y) * g.width + x];
}

const TransportRow* transport(int transportation_id)
{
    if (!g_transport) return nullptr;
    for (const TransportRow& r : *g_transport)
        if (r.id == transportation_id) return &r;
    return nullptr;
}

const std::vector<TransportRow>& transports()
{
    static const std::vector<TransportRow> none;
    return g_transport ? *g_transport : none;
}

bool group_crosses(int group, int attr)
{
    if (!g_tgroups || attr < 1 || attr > 32) return false;
    auto it = g_tgroups->find(group);
    return it != g_tgroups->end() && (it->second & (1u << (attr - 1))) != 0;
}

bool group_lands(int landing_group, int attr)
{
    if (!g_lgroups || attr < 1 || attr > 32) return false;
    auto it = g_lgroups->find(landing_group);
    return it != g_lgroups->end() && (it->second & (1u << (attr - 1))) != 0;
}

} // namespace field::baked
