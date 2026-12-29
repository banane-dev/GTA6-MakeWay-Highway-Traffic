#include "runtime.hpp"
#include <cstdlib>
#include <limits>
#include <string>

using namespace way;
static int checks;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"Failed at %s(%d) %s\n",__FILE__,__LINE__,#expr); std::exit(1); } ++checks; } while (0)
constexpr float nanf32=std::numeric_limits<float>::quiet_NaN();

#include "mock.hpp"
namespace sim {
static HMODULE localModule(const wchar_t* name) {
    wchar_t file[1024]{};
    CHECK(GetFullPathNameW(name,1024,file,nullptr));
    auto module=LoadLibraryExW(file,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    CHECK(module);
    return module;
}
static void pluginTests() {
    setup();
    const HMODULE host=localModule(L"build\\mock\\ViceHook.dll");
    auto symbol=GetProcAddress(host,"mockApi");
    CHECK(symbol);
    Hook* (*getApi)();
    std::memcpy(&getApi,&symbol,sizeof(symbol));
    app.hook.dll=host;
    *getApi()=app.hook;
    wchar_t path[1024]{};
    CHECK(GetFullPathNameW(L"build\\mock\\MakeWay.ini",1024,path,nullptr));
    const auto set=[&](const wchar_t* name,const wchar_t* val){
        CHECK(WritePrivateProfileStringW(L"MakeWay",name,val,path));
    };
    auto cfg=app.hook.settings();
    CHECK(cfg.enabled && !cfg.diagnostics && cfg.trafficPriority);
    set(L"TrafficPriority",L"0");
    CHECK(!readSettings(path).trafficPriority);
    set(L"TrafficPriority",L"1");
    set(L"Diagnostics",L"1");
    CHECK(readSettings(path).diagnostics);
    set(L"Diagnostics",L"-1");
    CHECK(!readSettings(path).diagnostics);
    set(L"Diagnostics",L"0");
    hostFiber=ConvertThreadToFiber(nullptr);
    CHECK(hostFiber);
    for (int attempt=0;attempt<6;++attempt) {
        s={};
        delay=INFINITE;
        s.version=attempt==0?1:layout::build;
        s.missing=attempt==1?id::segment:attempt==4?id::properties:attempt==5?id::priority:0;
        set(L"Enabled",attempt==2?L"0":L"1");
        logText.clear();
        HMODULE plugin=localModule(L"build\\MakeWay.asi");
        CHECK(script);
        child=CreateFiber(0,scriptFiber,nullptr);
        CHECK(child);
        SwitchToFiber(child);
        if (attempt==3) {
            CHECK(!delay && logText.find("MakeWay 1.0.1: ready")!=std::string::npos);
            s.bike=true;
            s.flagsA=s.flagsB=0;
            s.down=true;
            SwitchToFiber(child);
            CHECK(!delay && s.lookups==2 && !s.priorityOn && logText.find("ordinary road or exit")!=std::string::npos);
        } else {
            CHECK(delay==5000 && !s.lookups);
            CHECK(logText.find(attempt==0?"unsupported":attempt==2?"disabled in":"missing native")!=std::string::npos);
        }
        DeleteFiber(child);
        CHECK(FreeLibrary(plugin) && !script);
    }
    CHECK(ConvertFiberToThread());
    CHECK(FreeLibrary(host));
    std::puts("Release ASI loaded and unloaded in simulated ViceHook 0.3.4. INI, build and native checks passed.");
}

static void highway() {
    for (bool bike:{true,false}) {
        setup();
        s.bike=bike;
        frames(40);
        CHECK(!s.roadChecks && !s.lookups && !s.priorityOn);
        step(true);
        CHECK(s.priorityOn==1 && app.priority.owner==s.car && flags()==0x41);
        CHECK(logText.find("AI flag confirmed")!=std::string::npos);
        frames(1600,true); // over 25 seconds, even stationary in congestion
        CHECK(s.priorityOn==1 && !s.priorityOff && flags()==0x41);
        step(false,0);
        CHECK(!app.priority.active() && !Priority::previous() && flags()==0x40 && s.priorityOff==1);
        const int scans=s.roadChecks;
        frames(400);
        CHECK(scans==s.roadChecks && s.priorityOn==1);
        step(true,1); step(false,1); step(true,1); step(false,1);
        CHECK(s.priorityOn==3 && s.priorityOff==3);
        s.gameTime=0xfffffff0;
        step(true,1); step(false,55);
        CHECK(logText.find("off after 55 ms")!=std::string::npos);
        CHECK(s.priorityOn==s.priorityOff);
    }
    std::puts("Motorcycles and cars, stationary highway queue, long uninterrupted horn, release, rapid taps and clock wrap passed.");
}
static void hornAndBoost() {
    for (bool bike:{true,false}) {
        setup();
        s.bike=bike;
        s.hornSource=0;
        s.hornRequested=false;
        frames(8);
        CHECK(!s.audioChecks);
        // Tap or hold the shared control for boost without sounding a horn.
        step(true,1); step(false,1);
        frames(320,true);
        CHECK(!s.priorityOn && !s.priorityOff && !s.voiceChecks);
        s.hornRequested=true;
        frames(80,true); // even a request bit with no playback is insufficient
        CHECK(!s.priorityOn && s.voiceChecks==80);
        for (auto source:{2u,3u}) {
            s.hornSource=source;
            step(true);
            CHECK(!s.priorityOn);
        }
        // The same equipped vehicle can still honk, including after a
        // delayed audio start. No extra button press is required.
        s.hornSource=1;
        step(true);
        CHECK(s.priorityOn==1 && app.priority.active());
        s.hornSource=0;
        step(true,0);
        CHECK(!app.priority.active() && !Priority::previous() && s.priorityOff==1);
        CHECK(logText.find("driver horn inactive")!=std::string::npos);
        frames(100,true);
        CHECK(s.priorityOn==1 && s.priorityOff==1);
        s.hornSource=1;
        step(true);
        s.hornRequested=false; // audio tail after the driver stops honking
        step(true);
        CHECK(s.priorityOn==2 && s.priorityOff==2 && !app.priority.active());
        s.hornRequested=true;
        step(false);
        CHECK(s.priorityOn==2);
        for (auto missing:{&Sim::noAudio,&Sim::noSound}) {
            step(true);
            CHECK(app.priority.active());
            s.*missing=true;
            step(true);
            CHECK(!app.priority.active() && !Priority::previous());
            step(true);
            CHECK(s.priorityOn==s.priorityOff);
            s.*missing=false;
        }
        setup();
        s.bike=bike;
        s.hornSource=0;
        app.settings.diagnostics=true;
        frames(8,true);
        CHECK(logText.find("driver horn inactive")!=std::string::npos);
        CHECK(logText.find("priority on")==std::string::npos);
    }
    std::puts("Boost without a horn, delayed playback, horn/boost transitions, other sound sources and missing audio passed.");
}
static void roadTests() {
    setup();
    s.flagsA=s.flagsB=0;
    s.lanesA=s.lanesB=4;
    for (int i=0;i<320;++i) {
        s.pos.y+=.8f;
        s.a.y+=.8f;
        s.b.y+=.8f;
        step(true);
    }
    CHECK(!s.priorityOn && !s.priorityOff && s.lookups==640);
    s.flagsA=0x40;
    step(true);
    CHECK(!s.priorityOn);
    s.flagsB=0x44;
    step(true);
    CHECK(s.priorityOn==1);
    s.flagsA=0;
    step(true);
    CHECK(!app.priority.active() && s.priorityOff==1 && !Priority::previous());
    s.flagsA=0x40;
    step(true);
    CHECK(app.priority.active() && s.priorityOn==2);
    step(false);
    CHECK(!app.priority.active());
    for (auto gate:{&Sim::road,&Sim::segment,&Sim::propertiesA,&Sim::propertiesB}) {
        setup();
        step(true);
        s.*gate=false;
        step(true);
        CHECK(!app.priority.active() && s.priorityOff==1);
        frames(120,true);
        CHECK(s.priorityOn==1);
    }
    for (U32 flag:{0u,1u,0x80u,0x41u,0xc0u,0x400u}) {
        setup();
        s.flagsA=flag;
        frames(10,true);
        CHECK(!s.priorityOn);
    }
    for (int i=0;i<9;++i) {
        setup();
        switch (i) {
            case 0: s.pos.z=9; break;
            case 1: s.a.z=s.b.z=8; break;
            case 2: s.pos.x=16; break;
            case 3: s.dir={1,0}; break;
            case 4: s.a.x=nanf32; break;
            case 5: s.lanesA=0; break;
            case 6: s.a=s.b; break;
            case 7: s.pos.y=110.f; break;
            case 8: s.lanesA=0xffffffff; break;
        }
        frames(15,true);
        CHECK(!s.priorityOn && !app.priority.active());
    }
    setup(); s.bike=true;
    s.a={-60,1,-7}; s.b={60,1,7};
    s.dir={-1,0}; s.pos={0,6,.5f};
    s.lanesA=0; s.lanesB=3;
    step(true);
    CHECK(s.priorityOn==1);
    s.pos.z=-8.f;
    step(true);
    CHECK(s.priorityOff==1);
    std::puts("Urban avenues at speed, entry and exit during one honk, grade, bridges, crossing streets, sparse endpoints and missing classifications passed.");
}
static void safety() {
    for (auto gate:{&Sim::visible,&Sim::focused,&Sim::gameplay,&Sim::switching,&Sim::dead,
                    &Sim::absent,&Sim::passenger,&Sim::noCar,&Sim::air,&Sim::water,&Sim::siren}) {
        setup(); step(true);
        s.*gate=!(s.*gate);
        step(true,0);
        frames(80,true);
        CHECK(!app.priority.active() && s.priorityOn==1 && s.priorityOff==1);
    }
    setup(); s.bike=s.bicycle=true;
    frames(50,true);
    CHECK(!s.priorityOn);
    setup(); s.siren=true;
    frames(300,true); step(false);
    CHECK(!s.priorityOn && !s.priorityOff && s.siren);
    setup(); put(ai,0x10,0x41u);
    frames(80,true); step(false);
    CHECK(!s.priorityOn && !s.priorityOff && flags()==0x41);
    setup(); s.noAI=true;
    frames(80,true); step(false);
    CHECK(!s.priorityOn);
    setup(); step(true);
    s.car.b+=1; step(false);
    CHECK(!s.priorityOff && !app.priority.active() && !Priority::previous());
    setup(); step(true);
    CHECK(Priority::previous()==s.car);
    Priority::recover(app.hook,app.routes);
    Priority::recover(app.hook,app.routes);
    CHECK(!Priority::previous() && flags()==0x40 && s.priorityOff==1);
    setup(); s.ignorePriority=true;
    step(true); frames(16,true);
    CHECK(s.priorityOn==1 && s.priorityOff==1 && !app.priority.active());
    setup(); step(true);
    s.ignorePriority=true; step(false);
    CHECK(s.priorityOff==1 && Priority::previous()==s.car);
    s.ignorePriority=false;
    Priority::recover(app.hook,app.routes);
    CHECK(!Priority::previous() && s.priorityOff==2);
    setup();
    CHECK(layout::matches(base) && !layout::matches(0));
    for (auto e:layout::checks) {
        auto& byte=*reinterpret_cast<unsigned char*>(base+e.rva);
        byte^=1;
        CHECK(!layout::matches(base));
        byte^=1;
    }
    std::puts("Actual siren, prior priority, driver and focus changes, stale references, reload recovery, missing AI and build guards passed.");
}
}
int main() {
    sim::initImage();
    sim::highway();
    sim::hornAndBoost();
    sim::roadTests();
    sim::safety();
    sim::pluginTests();
    CHECK(VirtualFree(reinterpret_cast<void*>(sim::base),0,MEM_RELEASE));
    std::printf("%d offline checks passed.\n",checks);
}
