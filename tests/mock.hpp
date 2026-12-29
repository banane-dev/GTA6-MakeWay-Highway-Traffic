#pragma once
// Simulated ViceHook on the test process. Only the test host owns the
// synthetic game image. The test binary uses C++ callbacks for its AI lookup.
namespace sim {
static Addr base;
static unsigned char vehicle[0xC0], ai[0x80], audioComponent[0x30], voice[0x10];
template<class T> void put(unsigned char* buffer,size_t at,T value) {
    std::memcpy(buffer+at,&value,sizeof(value));
}
static U32 flags() {
    U32 value{};
    std::memcpy(&value,ai+0x10,sizeof(value));
    return value;
}
static void initImage() {
    auto* fake=static_cast<unsigned char*>(VirtualAlloc(nullptr,layout::imageSize,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    CHECK(fake);
    base=reinterpret_cast<Addr>(fake);
    IMAGE_DOS_HEADER dos{};
    dos.e_magic=IMAGE_DOS_SIGNATURE;
    dos.e_lfanew=0x100;
    IMAGE_NT_HEADERS64 nt{};
    nt.Signature=IMAGE_NT_SIGNATURE;
    nt.FileHeader.TimeDateStamp=layout::build;
    nt.FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;
    nt.OptionalHeader.Magic=IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    nt.OptionalHeader.SizeOfImage=layout::imageSize;
    put(fake,0,dos);
    put(fake,0x100,nt);
    for (auto e:layout::checks)
        std::memcpy(fake+e.rva,e.prefix,8);
}
struct Sim {
    Entity player{101,0xFACE000000000003}, car{1,0xabcdef0000000001};
    U64 model=0x1234567887654321;
    U32 gameTime=100, version=layout::build;
    bool down{}, visible=true, focused=true, gameplay=true, switching{}, dead{}, absent{}, passenger{};
    bool bike{}, bicycle{}, noCar{}, siren{}, air{}, water{}, noAI{}, ignorePriority{};
    bool hornRequested=true, noAudio{}, noSound{};
    U32 hornSource=1; // 0 silent, 1 driver, 2 script, 3 other
    int audioChecks{}, voiceChecks{};
    bool road=true, segment=true, propertiesA=true, propertiesB=true;
    Vec pos{0,0,1}, dir{0,1,0};
    Vec a{0,-45,0}, b{0,55,0};
    U32 lanesA=3, lanesB=0, flagsA=0x40,flagsB=0x40;
    int roadChecks{}, lookups{}, priorityOn{}, priorityOff{};
    U64 missing{}, args[20]{}, current{}, out[8]{};
    int argCount{};
} static s;
static Runtime app;
static std::string logText;
static void (*script)();
static void* hostFiber;
static void* child;
static DWORD delay;
static void CALLBACK scriptFiber(void*) { script(); }
static Addr resolve(Entity* e) {
    return *e==s.car ? reinterpret_cast<Addr>(vehicle) : 0;
}
static Addr mind(U32 i) {
    CHECK(i==17);
    return s.noAI?0:reinterpret_cast<Addr>(ai);
}
static Addr audio(U32 i) {
    CHECK(i==17);
    ++s.audioChecks;
    if (s.noAudio) return 0;
    // The shared button, the request bit and playback can vary separately.
    put(audioComponent,0x18,s.hornRequested ? 0x60000u : 0x20000u);
    put(audioComponent,0x28,s.noSound ? Addr{} : reinterpret_cast<Addr>(voice));
    return reinterpret_cast<Addr>(audioComponent);
}
static bool hornPlaying(Addr sound,U32 source) {
    CHECK(sound==reinterpret_cast<Addr>(voice) && source==1);
    ++s.voiceChecks;
    return s.hornSource==source;
}
template<class T> T argument(int i) {
    T v{};
    std::memcpy(&v,s.args+i,sizeof(v));
    return v;
}
template<class T> U64* result(T v) {
    std::memset(s.out,0,sizeof(s.out));
    std::memcpy(s.out,&v,sizeof(v));
    return s.out;
}
static U64* answer(bool yes) { return result<U64>(yes?0x98760001:0x98760000); }
static U64* native() {
    auto* a=s.args;
    const auto n=s.current;
    if (n==id::timer) return result(s.gameTime);
    if (n==id::pressed) {
        CHECK(s.argCount==2 && !a[0] && a[1]==0x63A0D258);
        return answer(s.down);
    }
    if (n==id::visible) return answer(s.visible);
    if (n==id::gameplay) return answer(s.gameplay);
    if (n==id::switching) return answer(s.switching);
    if (n==id::player) return result(s.player);
    if (n==id::vehicle) {
        CHECK(s.argCount==3 && argument<Entity>(0)==s.player && !a[2]);
        return result(s.absent?Entity{}:s.car);
    }
    if (n==id::bike || n==id::bicycle || n==id::automobile) {
        CHECK(s.argCount==1 && a[0]==s.model);
        return answer(n==id::bike?s.bike:n==id::bicycle?s.bicycle:!s.bike && !s.noCar);
    }
    if (n==id::road) {
        CHECK(s.argCount==4 && !a[2] && !a[3]);
        ++s.roadChecks;
        return answer(s.road);
    }
    if (n==id::segment) {
        CHECK(s.argCount==10 && !a[2] && !a[3] && !a[9]);
        CHECK(((a[4]|a[5]|a[6]|a[7]|a[8])&15)==0);
        const Vec p=argument<Vec>(0);
        CHECK(p.x==s.pos.x && p.y==s.pos.y && p.z==s.pos.z);
        if (!s.segment) return answer(false);
        *reinterpret_cast<Vec*>(a[4])=s.a;
        *reinterpret_cast<Vec*>(a[5])=s.b;
        *reinterpret_cast<U32*>(a[6])=s.lanesA;
        *reinterpret_cast<U32*>(a[7])=s.lanesB;
        *reinterpret_cast<float*>(a[8])=4.f;
        return answer(true);
    }
    if (n==id::properties) {
        ++s.lookups;
        CHECK(s.argCount==4 && ((a[2]|a[3])&15)==0);
        const Vec p=argument<Vec>(0);
        const bool start=p.x==s.a.x && p.y==s.a.y && p.z==s.a.z;
        CHECK(start || (p.x==s.b.x && p.y==s.b.y && p.z==s.b.z));
        if (!(start?s.propertiesA:s.propertiesB)) return answer(false);
        *reinterpret_cast<U32*>(a[2])=0x40; // never confuse density with road class
        *reinterpret_cast<U32*>(a[3])=start?s.flagsA:s.flagsB;
        return answer(true);
    }
    const Entity e=argument<Entity>(0);
    if (n==id::exists) return answer(e==s.car || e==s.player);
    if (n==id::dead) { CHECK(e==s.player); return answer(s.dead); }
    CHECK(e==s.car);
    if (n==id::isVehicle) return answer(true);
    if (n==id::occupant) {
        CHECK(s.argCount==3 && a[2]==0xffffffff);
        return result(s.passenger?Entity{200,4}:s.player);
    }
    if (n==id::model) return result(s.model);
    if (n==id::coords) return result(s.pos);
    if (n==id::forward) return result(s.dir);
    if (n==id::siren) return answer(s.siren);
    if (n==id::inAir) return answer(s.air);
    if (n==id::inWater) return answer(s.water);
    if (n==id::priority) {
        CHECK(s.argCount==3 && a[2]<=1);
        if (a[2]) ++s.priorityOn;
        else ++s.priorityOff;
        if (!s.ignorePriority) put(ai,0x10,(flags()&~1u)|static_cast<U32>(a[2]));
        return result(0);
    }
    std::fprintf(stderr,"Unexpected native %llx\n",n);
    CHECK(false);
    return nullptr;
}
static void setup() {
    Priority::remember({});
    s={};
    put(vehicle,0x9C,17u);
    put(ai,0x10,0x40u);
    app={};
    logText.clear();
    auto& h=app.hook;
    h.build=[](){return s.version;};
    h.has=[](U64 hash)->BOOL{return hash!=s.missing;};
    h.image=[](){return reinterpret_cast<void*>(base);};
    h.inView=[]()->BOOL{return s.focused;};
    h.log=[](const char* l){logText+=l; logText+='\n';};
    h.init=[](U64 hash){s.current=hash; s.argCount=0;};
    h.push=[](U64 val){s.args[s.argCount++]=val;};
    h.call=native;
    h.reg=[](HMODULE,void (*entry)()){script=entry;};
    h.unreg=[](HMODULE){script=nullptr;};
    h.wait=[](DWORD d){delay=d; SwitchToFiber(hostFiber);};
    app.routes={base,resolve,mind,audio,hornPlaying};
}
static void step(bool horn,U32 dt=16) {
    s.down=horn;
    s.gameTime+=dt;
    CHECK(app.step()==0);
}
static void frames(int count,bool horn=false) {
    for (int i=0;i<count;++i) step(horn);
}
}
