// Camera and performer cues from the installed Opera prefabs and their
// animation curves. See FF6_CHARACTER_SCENES_20261216.md for source locators.
enum class OperaSequence { Opening, Stage, Aria, Waltz };

struct MotionCue {
    double seconds;
    const wchar_t* text;
};

constexpr MotionCue opening_cues[] = {
    {0.8, L"Opera description orchestra and audience"},
    {5.8, L"Opera description curtain and stage"},
};
constexpr MotionCue prologue_cues[] = {
    {0.8, L"Opera description dark stage"},
    {9.0, L"Opera description narrator spotlight"},
    {46.0, L"Opera description Draco crosses the stage"},
    {60.4, L"Opera description chocobo riders"},
};
constexpr MotionCue draco_cues[] = {
    {0.8, L"Opera description Draco sings alone"},
};
constexpr MotionCue stage_close_cues[] = {
    {1.0, L"Opera description camera returns to the audience"},
};
constexpr MotionCue aria_setup_cues[] = {
    {1.0, L"Opera description castle backdrop"},
};
constexpr MotionCue first_verse_cues[] = {
    {1.0, L"Opera description Maria enters"},
    {5.0, L"Opera description Maria faces the audience"},
    {21.0, L"Opera description Maria walks as she sings"},
};
constexpr MotionCue second_verse_cues[] = {
    {3.5, L"Opera description Maria sings in profile"},
    {14.4, L"Opera description Maria crosses to the other side"},
};
constexpr MotionCue third_verse_cues[] = {
    {4.4, L"Opera description Maria turns back to the audience"},
    {10.9, L"Opera description Maria turns and walks away"},
};
constexpr MotionCue aria_bridge_cues[] = {
    {0.9, L"Opera description Maria moves through the castle set"},
    {13.4, L"Opera description Maria leaves the foreground"},
};
constexpr MotionCue duet_cues[] = {
    {4.7, L"Opera description Draco appears beside Maria"},
    {8.1, L"Opera description Draco and Maria dance"},
    {24.5, L"Opera description Draco fades away"},
    {27.5, L"Opera description Maria carries the bouquet"},
};
constexpr MotionCue balcony_cues[] = {
    {1.0, L"Opera description Maria climbs the stairs"},
    {7.0, L"Opera description Maria pauses at the balcony rail"},
    {17.2, L"Opera description Maria throws the bouquet"},
    {60.5, L"Opera description stars sweep across the sky"},
    {65.5, L"Opera description Chancellor approaches Maria"},
    {76.0, L"Opera description Maria lowers her head"},
    {84.6, L"Opera description Maria turns from the balcony"},
};
constexpr MotionCue dance_cues[] = {
    {1.0, L"Opera description waltz opens on the stage"},
    {3.2, L"Opera description dancing couples turn"},
    {9.0, L"Opera description waltz wide shot"},
};
constexpr MotionCue wedding_cues[] = {
    {1.0, L"Opera description wedding dancers"},
    {9.0, L"Opera description view widens over the dancers"},
    {19.7, L"Opera description soldiers cross between the dancers"},
    {30.8, L"Opera description Draco rides in on a chocobo"},
};
constexpr MotionCue duel_cues[] = {
    {1.0, L"Opera description Draco confronts Ralse"},
    {12.4, L"Opera description Maria closes her eyes and sings"},
    {18.9, L"Opera description Ralse raises his arm"},
    {27.3, L"Opera description Draco moves past Ralse"},
};

struct OperaShot {
    OperaSequence sequence;
    std::wstring_view object;
    bool timeline;
    std::span<const MotionCue> cues;
};
constexpr OperaShot opera_shots[] = {
    {OperaSequence::Opening, L"ALL_ROOT_01", true, opening_cues},
    {OperaSequence::Stage, L"ALL_ROOT_03", true, prologue_cues},
    {OperaSequence::Stage, L"ALL_ROOT_05", true, draco_cues},
    {OperaSequence::Stage, L"ALL_ROOT_06", true, stage_close_cues},
    {OperaSequence::Aria, L"ALL_ROOT00", false, aria_setup_cues},
    {OperaSequence::Aria, L"ALL_ROOT01", false, first_verse_cues},
    {OperaSequence::Aria, L"ALL_ROOT02", false, second_verse_cues},
    {OperaSequence::Aria, L"ALL_ROOT03", false, third_verse_cues},
    {OperaSequence::Aria, L"ALL_ROOT04", false, aria_bridge_cues},
    {OperaSequence::Aria, L"ALL_ROOT06", false, duet_cues},
    {OperaSequence::Aria, L"ALL_ROOT07", false, balcony_cues},
    {OperaSequence::Aria, L"SDS_ROOT_00", true, dance_cues},
    {OperaSequence::Waltz, L"DS_ROOT_00", true, wedding_cues},
    {OperaSequence::Waltz, L"DS_ROOT_01", true, duel_cues},
};

ref::Field fOperaObject{kOperaController, "currentObject"};
ref::Field fOperaAnimator{kOperaController, "currentAnimator"};
ref::Field fOperaTimeline{kOperaController, "currentTimeline"};
ref::Class kOperaAnimator{"UnityEngine", "Animator", k6};
ref::Method mOperaAnimatorState{kOperaAnimator, "GetCurrentAnimatorStateInfo", 1};
ref::Class kOperaDirector{"UnityEngine.Playables", "PlayableDirector", k6};
ref::Method mOperaDirectorTime{kOperaDirector, "get_time", 0};
ref::Class kOperaBehaviour{"UnityEngine", "Behaviour", k6};
ref::Method mOperaCameraEnabled{kOperaBehaviour, "get_enabled", 0};

// Unity's X64 value-return ABI for AnimatorStateInfo. The game calls the
// same method in its aria animation loops and reads these two float fields.
struct OperaAnimatorState {
    int32_t name, path, full_path;
    float normalized_time, length, speed, speed_multiplier;
    int32_t tag, loop;
};
static_assert(sizeof(OperaAnimatorState) == 36 && offsetof(OperaAnimatorState, normalized_time) == 12);

struct OperaMotionCursor {
    void* object = nullptr; // Equality token for this coroutine only.
    const OperaShot* shot = nullptr;
    size_t next = 0;
};
OperaMotionCursor opera_motion[4];
int32_t opera_camera_offsets[4] = {-1, -1, -1, -1};

const OperaShot* opera_shot(OperaSequence sequence, std::wstring_view name)
{
    if (name.ends_with(L"(Clone)")) name.remove_suffix(7);
    if (name.ends_with(L" ")) name.remove_suffix(1);
    for (const auto& shot : opera_shots)
        if (shot.sequence == sequence && shot.object == name) return &shot;
    return nullptr;
}

void emit_opera_motion(OperaMotionCursor& cursor, double time)
{
    // A large clock jump can skip a shot. Never backfill a series of
    // descriptions or queue them over a timed native input prompt.
    while (cursor.next < cursor.shot->cues.size()) {
        const auto& cue = cursor.shot->cues[cursor.next];
        if (time < cue.seconds) return;
        ++cursor.next;
        if (time - cue.seconds <= 1.5) {
            ffpr::say(T(cue.text), false);
            return;
        }
    }
}

void observe_opera_motion(OperaSequence sequence, void* self, void* opera, bool running, bool prompt)
{
    if (!frame::on_main_thread()) return;
    const auto index = static_cast<size_t>(sequence);
    auto& cursor = opera_motion[index];
    if (!running || !playing(opera)) {
        cursor = {};
        return;
    }
    if (opera_camera_offsets[index] < 0 || !ui::prefs::visual_descriptions_enabled() ||
        fieldnav::map_transition::is_state_changing()) return;
    auto* object = ref::rd<void*>(opera, fOperaObject);
    if (object != cursor.object) {
        cursor = {object, object ? opera_shot(sequence, unity::name(object)) : nullptr};
        // An asset can be assigned while the native camera is still switching.
        return;
    }
    if (!cursor.shot || cursor.next >= cursor.shot->cues.size()) return;
    double time = 0;
    if (cursor.shot->timeline) {
        if (auto* director = ref::rd<void*>(opera, fOperaTimeline))
            time = ref::call<double>(mOperaDirectorTime, director);
    } else if (auto* animator = ref::rd<void*>(opera, fOperaAnimator)) {
        const auto state = ref::call<OperaAnimatorState>(mOperaAnimatorState, animator, 0);
        time = state.normalized_time * state.length;
    }
    if (!std::isfinite(time) || time < cursor.shot->cues[cursor.next].seconds) return;
    auto* camera = il2cpp::read_field<void*>(self, opera_camera_offsets[index]);
    const bool visible = !prompt && !fieldnav::map_transition::is_screen_fading() &&
        unity::active_in_hierarchy(object) && unity::active_in_hierarchy(camera) &&
        ref::call<bool>(mOperaCameraEnabled, camera);
    if (visible) emit_opera_motion(cursor, time);
}

template <OperaSequence sequence>
struct OperaPlaybackHook {
    inline static MoveNext_t original = nullptr;
    inline static int32_t owner_offset = -1;

    static bool step(void* self, const void* mi)
    {
        const auto running = original(self, mi);
        hooks::guarded("FF6.Opera.SceneMotion", [&] {
            observe_opera_motion(sequence, self, opera_of(self, owner_offset), running, false);
        });
        return running;
    }

    static bool attach(const char* type, const char* label, const char* camera)
    {
        auto* target = coroutine_move_next(type, owner_offset, camera,
            &opera_camera_offsets[static_cast<size_t>(sequence)]);
        return target && opera_camera_offsets[static_cast<size_t>(sequence)] >= 0 &&
            hooks::attach_addr(target, label, reinterpret_cast<void*>(&step),
            reinterpret_cast<void**>(&original));
    }
};
