// check-sources: text.cpp
// Real opera detours share the native-boundary harness, without game/UI input.
#define main story_runtime_fixture_main
#include "ff6_story_runtime_check.cpp"
#undef main
#include "../src/games/ff6/opera.cpp"
namespace fixture {
struct Opera {bool playing=true,clicked=false,failed=false,timeup=false;void* canvas=nullptr;};
struct State {void* opera;};
bool canvas=false;int phase=0;
bool lyric_heading = false;
int questions = 0;
void* question(void* self, void*, void*, float, bool, const void*) { ++questions; return self; }
bool event_step(void* state,const void*){
    auto* opera=static_cast<Opera*>(static_cast<State*>(state)->opera);
    if(phase==0)canvas=true;
    else if(phase==1)canvas=false;
    else if(phase==2)opera->failed=true;
    return true;
}
bool timer_step(void* state,const void*){static_cast<Opera*>(static_cast<State*>(state)->opera)->timeup=true;return true;}
}
namespace ffpr::dialogue { void begin_opera_lyric_choice(bool has_heading) { fixture::lyric_heading = has_heading; } }
namespace ref { std::wstring str(void* value) { const auto* s=static_cast<fixture::RoofName*>(value);return {s->chars,static_cast<size_t>(s->length)}; } }
namespace il2cpp {
Class* find_nested_prefix(Class*,const char*){return nullptr;}
int32_t field_offset(Class*,const char*){return -1;}
Method* find_method(Class*,const char*,int){return nullptr;}
void* method_pointer(Method*){return nullptr;}
}
namespace hooks {bool attach_addr(void*,const char*,void*,void**){return false;} }
namespace unity {bool active_self(void* object){fixture::native();return object&&*static_cast<bool*>(object);} }
int main(){
    int failures=story_runtime_fixture_main();
    auto expect=[&](bool v,const char* name){if(!v){++failures;std::printf("FAIL %s\n",name);}};
    fixture::offsets={{"isPlaying",offsetof(fixture::Opera,playing)},
        {"clickedInteractiveIconButton",offsetof(fixture::Opera,clicked)},
        {"isFailedInteractiveIconButton",offsetof(fixture::Opera,failed)},
        {"isInteractiveTimeup",offsetof(fixture::Opera,timeup)},
        {"interactiveIconCanvasObject",offsetof(fixture::Opera,canvas)}};
    fixture::Opera opera;opera.canvas=&fixture::canvas;fixture::State state{&opera};
    ffpr::ff6::o_SelectMessage=&fixture::question;
    fixture::RoofName heading;
    heading.length=static_cast<int32_t>(ffpr::dialogue::kOperaLyricHeadingId.size());
    std::copy(ffpr::dialogue::kOperaLyricHeadingId.begin(),ffpr::dialogue::kOperaLyricHeadingId.end(),heading.chars);
    std::vector<void*> lyrics{&heading,&heading};
    fixture::speech.clear();
    expect(ffpr::ff6::d_SelectMessage(&opera,&heading,&lyrics,3.f,true,nullptr)==&opera && fixture::lyric_heading &&
           fixture::questions==1 && fixture::speech.empty(),"the native first question supplies a heading without speaking before the choice opens");
    ffpr::ff6::d_SelectMessage(&opera,nullptr,&lyrics,3.f,true,nullptr);
    expect(!fixture::lyric_heading,"a subsequent question with no native heading clears the earlier question");
    lyrics.pop_back();
    ffpr::ff6::d_SelectMessage(&opera,&heading,&lyrics,3.f,true,nullptr);
    expect(!fixture::lyric_heading,"a choice without the expected pair does not arm the lyric heading");
    ffpr::ff6::g_event_this=ffpr::ff6::g_timer_this=0;
    ffpr::ff6::o_EventMoveNext=&fixture::event_step;ffpr::ff6::o_TimerMoveNext=&fixture::timer_step;
    fixture::speech.clear();ffpr::ff6::d_EventMoveNext(&state,nullptr);
    expect(fixture::speech.size()==1&&fixture::speech.back()==L"Opera action: confirm now.","native canvas rising edge announces action window");
    ffpr::ff6::d_EventMoveNext(&state,nullptr);
    expect(fixture::speech.size()==1,"same native prompt occurrence is not repeated on each coroutine frame");
    fixture::phase=1;ffpr::ff6::d_EventMoveNext(&state,nullptr);
    fixture::phase=0;ffpr::ff6::d_EventMoveNext(&state,nullptr);
    expect(fixture::speech.size()==2,"a new prompt speaks identical content again");
    fixture::phase=2;ffpr::ff6::d_EventMoveNext(&state,nullptr);
    expect(fixture::speech.back()==L"Failed","existing failed flag feedback remains intact");
    fixture::canvas=false;const auto before=fixture::speech.size();ffpr::ff6::d_TimerMoveNext(&state,nullptr);
    expect(fixture::speech.size()==before+1&&fixture::speech.back()==L"Out of time","failure timer produces timeout feedback without claiming an action prompt");
    opera.playing=false;opera.failed=false;fixture::phase=0;const auto stopped=fixture::speech.size();ffpr::ff6::d_EventMoveNext(&state,nullptr);
    expect(fixture::speech.size()==stopped,"inactive opera cannot produce a prompt");
    fixture::map=118;fixture::ready=false;fixture::choice=true;
    const auto before_guide=fixture::speech.size();const auto jobs=fixture::jobs.size();
    ffpr::ff6::story::next(true);
    expect(fixture::speech.size()==before_guide && fixture::jobs.size()==jobs,
           "Puzzle Guide keeps lyric solutions out of the native choice");
    fixture::choice=false;fixture::ready=true;
    const auto began=std::chrono::steady_clock::now();
    opera.playing=true;opera.failed=false;fixture::phase=1;
    for(int i=0;i<7200;++i)ffpr::ff6::d_EventMoveNext(&state,nullptr);
    const double aggregate=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count();
    std::printf("Opera fixture: 7200 actual coroutine-detour callbacks aggregate %.3fms; fake native/speech boundaries, natural frames/audio unmeasured\n",aggregate);
    std::printf("FF6 opera producer check: %d failures\n",failures);return failures?1:0;
}
