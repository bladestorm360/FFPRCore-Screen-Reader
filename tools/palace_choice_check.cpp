// check-sources: text.cpp
// Actual native choice observer and story-controller integration, no game run.
#define FFPR_PALACE_REAL
#define main retained_story_runtime_main
#include "ff6_story_runtime_check.cpp"
#undef main
#include "../src/games/ff6/palace/choices.cpp"
#include <numeric>
namespace palace_fixture {
struct Counter {int32_t clock=1,address=2;};
struct Operands {void* strings=nullptr;};
struct Mnemonic {void* opcode=nullptr;void* operands=nullptr;};
struct Core {void* counter=nullptr;void* instructions=nullptr;void* current=nullptr;};
int originals=0,local_reads=0,cases=0,failures=0;
bool vector_hint=false;
void check(bool pass,const char* name){++cases;if(!pass){++failures;std::printf("FAIL %s\n",name);}}
int original(void*,const void*){++originals;return 17;}
fixture::RoofName key(std::wstring_view s){fixture::RoofName out;out.length=int(s.size());std::copy(s.begin(),s.end(),out.chars);out.chars[s.size()]=0;return out;}
struct NativeQuestion {
    std::array<fixture::RoofName,6> keys;
    fixture::RoofName msg=key(L"Msg"),wait=key(L"Wait"),select=key(L"Select"),prompt;
    std::vector<void*> options=std::vector<void*>(6),message=std::vector<void*>(1),empty;
    Operands choice_args{&options},msg_args{&message},empty_args{&empty};
    Mnemonic before{&msg,&msg_args},pause{&wait,&empty_args},current{&select,&choice_args};
    std::vector<void*> instructions{&before,&pause,&current};Counter pc;
    Core core{&pc,&instructions,&current};
    void set(std::initializer_list<std::wstring_view> values,std::wstring_view preceding={}) {
        for(size_t i=0;i<6;++i){keys[i]=key(L"");options[i]=nullptr;}
        size_t i=0;for(const auto value:values){keys[i]=key(value);options[i]=&keys[i];++i;}
        prompt=key(preceding);message[0]=&prompt;pc={1,2};core.current=&current;
    }
    void observe(){check(ffpr::ff6::palace::d_select(&core,nullptr)==17,"native Select result is preserved");}
};
}
namespace ffpr::dialogue {
void begin_vector_choice(bool guided) {palace_fixture::vector_hint=guided;}
std::wstring visible_choice_label(int index) {return index==0?L"Yes":index==1?L"No":L"";}
}
namespace field::map_state {
std::optional<int> local_value(int map,int index){fixture::native();++palace_fixture::local_reads;return map==fixture::map?fixture::flags.local[size_t(index)]:std::nullopt;}
}
int main(){
    // The retained controller runs with unavailable bindings first; its older
    // guides retain their exact behavior and do not acquire a generic choice.
    if(retained_story_runtime_main())return 1;
    using namespace palace_fixture;using namespace ffpr::ff6::palace;
    fixture::offsets["<programCounter>k__BackingField"]=offsetof(Core,counter);
    fixture::offsets["<clockCount>k__BackingField"]=offsetof(Counter,clock);
    fixture::offsets["<currentAddress>k__BackingField"]=offsetof(Counter,address);
    fixture::offsets["mnemonics"]=offsetof(Core,instructions);
    fixture::offsets["currentInstruction"]=offsetof(Core,current);
    fixture::offsets["mnemonic"]=offsetof(Mnemonic,opcode);
    fixture::offsets["operands"]=offsetof(Mnemonic,operands);
    fixture::offsets["sValues"]=offsetof(Operands,strings);
    check(install_choices()==1,"all named native bindings install one Select observation");o_select=&original;
    fixture::flags.scenario.fill(0);fixture::flags.local.fill(0);fixture::map=177;fixture::choice=true;fixture::ready=false;
    events::fire(events::Kind::MapChanged);NativeQuestion q;
    constexpr std::wstring_view ids[9][3]={
      {L"E0502_00_177_c_01",L"E0502_00_177_c_02",L"E0502_00_177_c_03"},
      {L"E0502_01_177_c_01",L"E0502_01_177_c_02",L"E0502_01_177_c_03"},
      {L"E0502_02_177_c_01",L"E0502_02_177_c_02",L"E0502_02_177_c_03"},
      {L"E0502_03_177_c_01",L"E0502_03_177_c_02",L"E0502_03_177_c_03"},
      {L"E0502_04_177_c_01",L"E0502_04_177_c_02",L"E0502_04_177_c_03"},
      {L"E0502_06_177_c_01",L"E0502_06_177_c_02",L""},
      {L"E0502_07_177_c_01",L"E0502_07_177_c_02",L""},
      {L"E0502_08_177_c_01",L"E0502_08_177_c_02",L""},
      {L"E0504_00_177_c_01",L"E0504_00_177_c_02",L"E0504_00_177_c_03"}};
    for(int menu=0;menu<9;++menu){
        if(menu>=5&&menu<=7)q.set({ids[menu][0],ids[menu][1]});
        else q.set({ids[menu][0],ids[menu][1],ids[menu][2]},menu==4?L"E0502_04_177_a_01":L"");
        q.observe();
        check(!choice_available()&&choice_instruction().empty(),"banquet responses remain native choices without a puzzle answer");
    }
    for(auto prompt:{L"E0504_02_177_a_01",L"E0504_01_177_a_01",L"E0505_00_177_a_01",L"E0504_03_177_a_01"}){
        q.set({},prompt);q.observe();
        check(!choice_available()&&choice_instruction().empty(),"banquet continuation and optional combat are outside navigation guidance");
    }
    fixture::map=176;events::fire(events::Kind::MapChanged);q.set({},L"E0474_00_999_a_25");q.observe();
    check(choice_instruction()==L"Choose No.","early tour exit names the displayed answer that returns to unvisited soldiers");
    for(int i=230;i<=253;++i)fixture::flags.scenario[size_t(i)]=1;
    check(choice_instruction()==L"Choose Yes.","early finish names the displayed answer only after all24 native receipts");
    fixture::flags.scenario[241].reset();check(choice_instruction()==L"Story guidance is waiting for current game state.","unknown soldier receipt does not certify the full tour");
    fixture::nav_guidance=false;const int before_reads=fixture::scalar_reads;check(choice_instruction()==L"Navigation puzzle guidance is off"&&fixture::scalar_reads==before_reads,"disabled tour type reads no flags and reveals no answer");fixture::nav_guidance=true;
    fixture::map=177;events::fire(events::Kind::MapChanged);q.set({ids[0][0],ids[0][1],ids[0][2]});q.observe();
    const auto requests=fixture::requests,reads=fixture::state_reads;const auto spoken=fixture::speech.size();
    ffpr::ff6::story::next(true);
    check(fixture::speech.size()==spoken&&fixture::requests==requests&&fixture::state_reads==reads,
          "Shift+G does not supply a banquet answer or start any route while its native choice is open");
    const int copied=fixture::string_reads;q.pc.clock=2;
    const auto began=std::chrono::steady_clock::now();for(int i=0;i<10000;++i)d_select(&q.core,nullptr);
    const double waiting_ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count();
    check(fixture::string_reads==copied,"ten thousand waiting ticks copy no strings or arrays");
    q.pc={1,-1};q.observe();check(!choice_available(),"invalid native PC retires the prior question");
    q.pc={1,2};q.core.current=&q.before;q.observe();check(!choice_available(),"current-instruction mismatch cannot certify a question");q.core.current=&q.current;
    q.set({ids[0][0],ids[0][0],ids[0][2]});q.observe();check(!choice_available(),"duplicate menu keys fail closed");
    q.set({ids[0][0],ids[0][1],ids[0][2]});q.keys[0].length=32;q.observe();check(!choice_available(),"overlong source key cannot leave a partial answer");
    q.set({ids[0][0],ids[0][1],ids[0][2]});q.options.resize(5);q.observe();check(!choice_available(),"truncated native option array fails closed");q.options.resize(6);
    q.set({ids[0][0],ids[0][1],ids[0][2]});q.observe();events::fire(events::Kind::MapChanging);check(!choice_available(),"map lifetime retires native question ownership");
    fixture::map=143;events::fire(events::Kind::MapChanged);
    ffpr::ff6::story::g_active=true;
    ffpr::ff6::story::g_last_goal.emplace();
    ffpr::ff6::story::g_last_goal->map_id=143;
    ffpr::ff6::story::g_last_goal->entity_id=61;
    q.set({},L"E0373_00_143_a_03");q.observe();
    check(vector_hint&&!choice_available(),"the actual Returner question arms the native Vector read only");
    q.set({},L"fixture_unrelated_question");q.observe();
    check(!vector_hint,"another Select on the same map cannot reuse the hint");
    ffpr::ff6::story::g_active=false;
    q.set({},L"E0373_00_143_a_03");q.observe();
    check(!vector_hint,"ordinary Returner dialogue keeps ordinary choice speech with the guide inactive");
    events::fire(events::Kind::MapChanging);
    fixture::map=1;events::fire(events::Kind::MapChanged);const int outside=fixture::string_reads;d_select(&q.core,nullptr);
    check(fixture::string_reads==outside&&!choice_available(),"unrelated maps perform no question capture");
    check(fixture::wrong_owner==0&&originals>=10000,"all observation is owner-only and preserves every original Select call");
    std::printf("Palace choice:%d assertions/%d failures;10000 native waiting detours %.3fms aggregate, throttled fixture not game responsiveness\n",cases,failures,waiting_ms);return failures?1:0;
}
