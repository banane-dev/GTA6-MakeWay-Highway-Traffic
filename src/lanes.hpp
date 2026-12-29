#pragma once
#include "traffic.hpp"
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>

namespace way {
inline bool plausible(Addr p,size_t bytes) {
    return p>=0x10000 && p<0x800000000000ULL && bytes<=0x800000000000ULL-p;
}
inline bool readBytes(Addr p,void* out,size_t size) {
    if (!plausible(p,size)) return false;
    __try { std::memcpy(out,reinterpret_cast<const void*>(p),size); return true; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return false; }
}
template<class T> inline bool readAt(Addr p,T& value) {
    return readBytes(p,&value,sizeof(value));
}

// GTA VI 1.0.2.1, read-only vehicle AI and horn lookups. Vehicle AI layout
// research by KronosQC. See NOTICES.txt and tests/compatibility.py.
namespace layout {
constexpr U32 build=1794606036, imageSize=0x0B06D000;
struct Entry { Addr rva; unsigned char prefix[8]; };
constexpr Entry resolve{0x00D35050,{0x56,0x48,0x83,0xEC,0x20,0xE8,0x76,0x22}};
constexpr Entry mind{0x04E24670,{0x89,0xC8,0x25,0x00,0x00,0x3E,0x00,0x3D}};
constexpr Entry audio{0x04EC34B0,{0x89,0xC8,0x25,0x00,0x00,0x3E,0x00,0x3D}};
constexpr Entry hornPlaying{0x00AC7E30,{0x56,0x57,0x48,0x83,0xEC,0x28,0x89,0xD6}};
constexpr Entry checksSource{0x00AC7E66,{0x39,0xB7,0xA0,0x00,0x00,0x00,0x0F,0x94}};
constexpr Entry checks[]={resolve,mind,audio,hornPlaying,checksSource};
inline bool matches(Addr base) {
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 nt{};
    if (!plausible(base,imageSize) || !readAt(base,dos) || dos.e_magic!=IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew<64 || dos.e_lfanew>4096 || !readAt(base+dos.e_lfanew,nt) ||
        nt.Signature!=IMAGE_NT_SIGNATURE || nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
        nt.FileHeader.TimeDateStamp!=build || nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        nt.OptionalHeader.SizeOfImage!=imageSize) return false;
    for (const Entry& e:checks) {
        unsigned char actual[8]{};
        if (!readBytes(base+e.rva,actual,sizeof(actual)) ||
            std::memcmp(actual,e.prefix,sizeof(actual))) return false;
    }
    return true;
}
} // namespace layout

struct Routes {
    Addr base{};
    Addr (*resolve)(Entity*){};
    Addr (*mind)(U32){};
    Addr (*audio)(U32){};
    bool (*hornPlaying)(Addr,U32){};
    bool attach(Addr image) {
        if (!layout::matches(image)) return false;
        base=image;
        resolve=reinterpret_cast<decltype(resolve)>(base+layout::resolve.rva);
        mind=reinterpret_cast<decltype(mind)>(base+layout::mind.rva);
        audio=reinterpret_cast<decltype(audio)>(base+layout::audio.rva);
        hornPlaying=reinterpret_cast<decltype(hornPlaying)>(base+layout::hornPlaying.rva);
        return true;
    }

    // The control is shared with nitrous. Check both the driver's request
    // and a live horn voice from that driver on this particular vehicle.
    // A script horn, a lingering voice or a silent request alone cannot pass.
    bool playerHorn(Entity car) const {
        constexpr U32 requested=1u<<18, driver=1;
        alignas(16) Entity handle=car;
        const Addr vehicle=resolve(&handle);
        U32 index{}, flags{};
        if (!plausible(vehicle,0xa0) || !readAt(vehicle+0x9c,index)) return false;
        const Addr component=audio(index);
        Addr sound{};
        if (!plausible(component,0x30) || !readAt(component+0x18,flags) ||
            !(flags&requested) || !readAt(component+0x28,sound) || !plausible(sound,sizeof(Addr)))
            return false;
        return hornPlaying(sound,driver);
    }

    // Read-only confirmation for the traffic native. In this build its
    // setter updates bit 0 here and registers the vehicle for AI yielding.
    // No real siren, light control or audio state is changed by MakeWay.
    enum class PriorityState { Unknown, Off, On };
    PriorityState priorityState(Entity car) const {
        alignas(16) Entity handle=car;
        const Addr vehicle=resolve(&handle);
        U32 index{}, flags{};
        if (!plausible(vehicle,0xa0) || !readAt(vehicle+0x9c,index)) return PriorityState::Unknown;
        const Addr ai=mind(index);
        if (!plausible(ai,0x14) || !readAt(ai+0x10,flags)) return PriorityState::Unknown;
        return (flags&1) ? PriorityState::On : PriorityState::Off;
    }

};
} // namespace way
