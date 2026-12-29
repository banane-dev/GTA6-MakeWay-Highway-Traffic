#pragma once
#include "lanes.hpp"
#include <cstdio>
#include <cwchar>
#include <iterator>

namespace way {
// GTA VI NativeDB / ViceHook. Entity and vector arguments occupy two cells.
// Model queries retain the entire 64-bit key.
namespace id {
constexpr U64 timer=0x582C0998B0981713, pressed=0x6A8DA5B50C5DE432;
constexpr U64 switching=0xAD6886E212DF34E0, visible=0x0430B50DC8065BD9, gameplay=0xB7CB1BED799F158E;
constexpr U64 player=0x6471F11FF69D8A77, exists=0xD1F0E9882BD42914;
constexpr U64 vehicle=0xE5D157829F6B52FE, occupant=0x8F49AC9944BF22DD, dead=0x7736AFC7CCE82124;
constexpr U64 model=0x6DEF2C9A2589560C, automobile=0x53852E42645E00E9;
constexpr U64 bike=0xDEDA33888CCE42E0, bicycle=0xD7CA5AE9D45F5198;
constexpr U64 coords=0x6C660BB25792A0F9, forward=0xA44F6468DBED263F;
constexpr U64 isVehicle=0xA03313B33C26950B, siren=0x2BD8340A7E0612F6;
constexpr U64 inAir=0xB68DFF497791C813, inWater=0x53BB98DC221A3EDA;
constexpr U64 road=0x03AC94F6EDA40B54, segment=0x5A8F016DECD0AD44, properties=0x578EFCBCA05A775E;
constexpr U64 priority=0x313396396BBC68B5; // SET_VEHICLE_ACT_AS_IF_HAS_SIREN_ON
constexpr U64 required[]={timer,pressed,switching,visible,gameplay,player,exists,vehicle,occupant,
    dead,model,automobile,bike,bicycle,coords,forward,isVehicle,siren,inAir,inWater,road,segment,properties,priority};
constexpr U32 horn=0x63A0D258; // INPUT_VEH_HORN
}

inline Settings readSettings(const wchar_t* path) {
    auto number=[path](const wchar_t* key,int low,int high,int fallback) {
        wchar_t value[32]{};
        const DWORD len=GetPrivateProfileStringW(L"MakeWay",key,L"",value,32,path);
        if (!len || len>=31) return fallback;
        wchar_t* end{};
        const long parsed=std::wcstol(value,&end,10);
        return *end || parsed<low || parsed>high ? fallback : static_cast<int>(parsed);
    };
    Settings s;
    s.enabled=number(L"Enabled",0,1,1)!=0;
    s.diagnostics=number(L"Diagnostics",0,1,0)!=0;
    s.trafficPriority=number(L"TrafficPriority",0,1,1)!=0;
    return s;
}

struct Hook {
    HMODULE dll{};
    void (*reg)(HMODULE,void(*)()){};
    void (*unreg)(HMODULE){};
    void (*wait)(DWORD){};
    void (*log)(const char*){};
    U32 (*build)(){};
    void* (*image)(){};
    BOOL (*inView)(){};
    BOOL (*has)(U64){};
    void (*init)(U64){};
    void (*push)(U64){};
    U64* (*call)(){};

    template<class T> bool bind(const char* name,T& fn) {
        const auto address=GetProcAddress(dll,name);
        static_assert(sizeof(address)==sizeof(fn));
        std::memcpy(&fn,&address,sizeof(fn));
        return fn!=nullptr;
    }
    bool attach() {
        dll=GetModuleHandleW(L"ViceHook.dll");
        return dll && bind("scriptRegister",reg) && bind("scriptUnregister",unreg) &&
            bind("scriptWait",wait) && bind("logLine",log) && bind("getGameVersion",build) &&
            bind("getGameBase",image) && bind("gameInView",inView) && bind("nativeExists",has) &&
            bind("nativeInit",init) && bind("nativePush64",push) && bind("nativeCall",call);
    }
    Settings settings() const {
        // The ASI may be loaded from a temporary copy by ViceHook.
        wchar_t file[1024]{};
        const DWORD length=GetModuleFileNameW(dll,file,1024);
        if (length==0 || length>=std::size(file)) return {};
        auto* slash=std::wcsrchr(file,L'\\');
        if (!slash || wcscpy_s(slash+1,std::size(file)-(slash+1-file),L"MakeWay.ini")) return {};
        return readSettings(file);
    }
    template<class T> void arg(const T& v) const {
        static_assert(sizeof(T)<=16);
        U64 cells[2]{};
        std::memcpy(cells,&v,sizeof(v));
        push(cells[0]);
        if constexpr (sizeof(T)>8) push(cells[1]);
    }
    template<class R=U32,class... A> R get(U64 native,A... args) const {
        init(native);
        (arg(args),...);
        const U64* data=call();
        R result{};
        if (data) std::memcpy(&result,data,sizeof(result));
        return result;
    }
    template<class... A> bool yes(U64 native,A... args) const { return (get(native,args...) & 255)!=0; }
    bool exists(Entity e) const { return e && yes(id::exists,e); }
    const char* playerBlock(Car& me) const {
        if (!inView() || yes(id::switching) || !yes(id::visible) || !yes(id::gameplay)) return "gameplay inactive";
        const Entity ped=get<Entity>(id::player);
        if (!exists(ped) || yes(id::dead,ped,1)) return "no active player";
        me.id=get<Entity>(id::vehicle,ped,0);
        if (!exists(me.id) || !yes(id::isVehicle,me.id)) return "no current vehicle";
        if (get<Entity>(id::occupant,me.id,-1)!=ped) return "not in the driver seat";
        if (yes(id::inAir,me.id) || yes(id::inWater,me.id)) return "airborne or in water";
        if (yes(id::siren,me.id)) return "real siren active";
        const U64 model=get<U64>(id::model,me.id);
        if (!model) return "no vehicle model";
        me.motorcycle=yes(id::bike,model);
        if (me.motorcycle ? yes(id::bicycle,model) : !yes(id::automobile,model))
            return "unsupported vehicle type";
        me.pos=get<Vec>(id::coords,me.id,1);
        me.dir=get<Vec>(id::forward,me.id);
        if (!me.pos.valid() || !me.dir.valid()) return "invalid position";
        return nullptr;
    }

    bool flags(Vec pos,U32& value) const {
        alignas(16) U32 density[4]{}, result[4]{};
        if (!yes(id::properties,pos,density,result)) return false;
        value=result[0];
        return true;
    }

    const char* roadBlock(const Car& me,Road& r) const {
        if (!yes(id::road,me.pos,Entity{})) return "off road";
        // GET_CLOSEST_ROAD writes two aligned 16-byte positions, two lane
        // counts and a float. Use both actual node positions because the
        // properties lookup alone has a search radius of only 9.9 metres.
        alignas(16) U32 lanesA[4]{},lanesB[4]{};
        alignas(16) float width[4]{};
        if (!yes(id::segment,me.pos,0.f,0,&r.a,&r.b,lanesA,lanesB,width,0)) return "no road link";
        r.lanesA=lanesA[0];
        r.lanesB=lanesB[0];
        if (const char* reason=r.geometry(me)) return reason;
        r.a.pad=r.b.pad=0;
        if (!flags(r.a,r.flagsA) || !flags(r.b,r.flagsB)) return "unclassified";
        return r.highway()?nullptr:"ordinary road or exit";
    }
};
} // namespace way
