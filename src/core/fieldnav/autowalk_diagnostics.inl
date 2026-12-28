namespace diagnostics {
namespace {
using field::baked_route::Cell;
struct Motion {
    Cell from{}, to{};
    unity::Vec2 offered{}, received{};
    uint64_t offered_frame = 0, received_frame = 0;
    bool has_offer = false, has_input = false;
};

// One Storyline walk, including a possible native transfer after a stop.
// The trace owns no game pointers and performs no reads of native objects.
struct Trace {
    unsigned id = 0, leg = 0, records = 0, decisions = 0;
    int map = 0, next_map = 0, arrival = 0;
    bool walking = false, departing = false, awaiting_leg = false;
    Motion motion;
};
Trace trace;
unsigned serial = 0;

bool record()
{
    constexpr unsigned max_records = 48;
    if (trace.records >= max_records) return false;
    if (++trace.records == max_records) {
        LOGF("[AutowalkTrace] request=%u trace limit reached", trace.id);
        return false;
    }
    return true;
}

void start(const field::baked_nav::MapGoal* goal)
{
    if (!frame::on_main_thread()) return;
    trace = {};
    if (!goal || !goal->storyline) return;
    trace.id = ++serial;
    trace.walking = true;
    if (record()) LOGF("[AutowalkTrace] request=%u goal-map=%d entity=%d goal=(%d,%d,L%d)",
        trace.id, goal->map_id, goal->entity_id, goal->cell.x, goal->cell.y, goal->cell.layer);
}

void accept(int map, const field::PathInfo& path)
{
    if (!frame::on_main_thread() || !trace.walking) return;
    ++trace.leg;
    trace.map = map;
    trace.next_map = path.next_map_id;
    trace.awaiting_leg = false;
    trace.departing = false;
    trace.decisions = 0;
    trace.motion = {};
    if (path.walk_phases.empty() || !record()) return;
    const auto& first = path.walk_phases.front().cells;
    const auto& last = path.walk_phases.back().cells;
    const auto from = first.empty() ? Cell{-1, -1, -1} : first.front();
    const auto end = last.empty() ? Cell{-1, -1, -1} : last.back();
    LOGF("[AutowalkTrace] request=%u leg=%u accepted map=%d next=%d steps=%d from=(%d,%d,L%d) end=(%d,%d,L%d)",
         trace.id, trace.leg, map, path.next_map_id, path.step_count,
         from.x, from.y, from.layer, end.x, end.y, end.layer);
}

enum class Decision { NativeAxis, EdgeVeto, Stalled, LandingRejected, ContinuationExpired };
void decision(Decision reason, const char* label, Cell at = {-1, -1, -1}, unity::Vec2 axis = {})
{
    if (!frame::on_main_thread() || !trace.walking) return;
    const unsigned bit = 1u << static_cast<unsigned>(reason);
    if (trace.decisions & bit) return;
    trace.decisions |= bit;
    if (record()) LOGF("[AutowalkTrace] request=%u leg=%u %s frame=%llu map=%d landing=%d at=(%d,%d,L%d) axis=(%.3f,%.3f)",
         trace.id, trace.leg, label, static_cast<unsigned long long>(frame::count()),
         trace.map, trace.arrival, at.x, at.y, at.layer, axis.x, axis.y);
}

void offer(Cell from, Cell to, unity::Vec2 axis)
{
    if (!frame::on_main_thread() || !trace.walking || trace.awaiting_leg || trace.departing) return;
    auto& motion = trace.motion;
    const bool first = !motion.has_offer;
    motion.from = from;
    motion.to = to;
    motion.offered = axis;
    motion.offered_frame = frame::count();
    motion.has_offer = true;
    if (first && record()) LOGF("[AutowalkTrace] request=%u leg=%u first-offer frame=%llu from=(%d,%d,L%d) to=(%d,%d,L%d) axis=(%.3f,%.3f)",
         trace.id, trace.leg, static_cast<unsigned long long>(motion.offered_frame),
         from.x, from.y, from.layer, to.x, to.y, to.layer, axis.x, axis.y);
}

void boundary(const char* event, int map, const Cell* where)
{
    if (!record()) return;
    const auto at = where ? *where : Cell{-1, -1, -1};
    const auto& m = trace.motion;
    LOGF("[AutowalkTrace] request=%u leg=%u %s map=%d next=%d following=%d at=(%d,%d,L%d) "
         "offer=%d frame=%llu from=(%d,%d,L%d) to=(%d,%d,L%d) axis=(%.3f,%.3f) input=%d frame=%llu axis=(%.3f,%.3f)",
         trace.id, trace.leg, event, map, trace.next_map, trace.walking, at.x, at.y, at.layer,
         m.has_offer, static_cast<unsigned long long>(m.offered_frame),
         m.from.x, m.from.y, m.from.layer, m.to.x, m.to.y, m.to.layer, m.offered.x, m.offered.y,
         m.has_input, static_cast<unsigned long long>(m.received_frame), m.received.x, m.received.y);
}

void stop(std::source_location source)
{
    if (!frame::on_main_thread() || !trace.walking) return;
    if (record()) {
        const std::string_view file = source.file_name();
        const auto base = file.substr(file.find_last_of("/\\") + 1);
        LOGF("[AutowalkTrace] request=%u leg=%u stop-source=%.*s:%u frame=%llu",
            trace.id, trace.leg, static_cast<int>(base.size()), base.data(),
            static_cast<unsigned>(source.line()), static_cast<unsigned long long>(frame::count()));
    }
    boundary("stopped", trace.awaiting_leg ? trace.arrival : trace.map, nullptr);
    trace.walking = false;
}
}

void native_input(unity::Vec2 axis)
{
    if (!frame::on_main_thread() || !trace.id || trace.awaiting_leg || trace.departing) return;
    auto& motion = trace.motion;
    const bool first = !motion.has_input;
    motion.received = axis;
    motion.received_frame = frame::count();
    motion.has_input = true;
    if (first && record()) LOGF("[AutowalkTrace] request=%u leg=%u first-input frame=%llu following=%d axis=(%.3f,%.3f)",
         trace.id, trace.leg, static_cast<unsigned long long>(motion.received_frame), trace.walking, axis.x, axis.y);
}

void departing(int map, const Cell* at)
{
    if (!frame::on_main_thread() || !trace.id || trace.departing ||
        map != (trace.awaiting_leg ? trace.arrival : trace.map)) return;
    boundary("departure", map, at);
    trace.departing = true;
}

void landed(int map)
{
    if (!frame::on_main_thread() || !trace.id || !trace.departing) return;
    if (record()) LOGF("[AutowalkTrace] request=%u leg=%u landing map=%d expected=%d following=%d",
         trace.id, trace.leg, map, trace.next_map, trace.walking);
    if (!trace.walking) { trace = {}; return; }
    trace.arrival = map;
    trace.awaiting_leg = true;
    trace.departing = false;
    trace.motion = {};
}
}
