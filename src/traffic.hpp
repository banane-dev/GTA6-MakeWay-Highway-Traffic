#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace way {
using U32 = std::uint32_t;
using U64 = std::uint64_t;
using Addr = std::uintptr_t;

struct Settings {
    bool enabled=true, trafficPriority=true, diagnostics=false;
};

struct Entity {
    U64 a{}, b{};
    bool operator==(const Entity&) const = default;
    explicit operator bool() const { return (a | b) != 0; }
};

struct Vec {
    float x{}, y{}, z{}, pad{};
    Vec operator-(Vec p) const { return {x-p.x,y-p.y,z-p.z}; }
    float dot(Vec p) const { return x*p.x+y*p.y; }
    float length() const { return std::sqrt(dot(*this)); }
    bool valid() const { return std::abs(x)<50000 && std::abs(y)<50000 && std::abs(z)<5000; }
};
static_assert(sizeof(Vec)==16 && sizeof(Entity)==16 && sizeof(Addr)==8);

struct Car {
    Entity id{};
    Vec pos{}, dir{};
    bool motorcycle{};
};

// Classify the actual road segment. A nearby motorway on another level
// or a crossing with a different direction cannot qualify the player.
struct Road {
    alignas(16) Vec a{}, b{};
    U32 lanesA{}, lanesB{}, flagsA{}, flagsB{};
    float height{}, distance{};
    static constexpr U32 freeway=0x40;
    static constexpr U32 other=0x01|0x80;

    const char* geometry(const Car& me) {
        if (!a.valid() || !b.valid() || !me.pos.valid() || !me.dir.valid() ||
            lanesA>8 || lanesB>8 || !(lanesA+lanesB)) return "invalid road";
        const Vec along=b-a, delta=me.pos-a;
        const float len=along.length(), facing=me.dir.length();
        if (len<.25f || len>1600.f || facing<.8f || facing>1.2f ||
            std::abs(along.dot(me.dir))<.70f*len*facing) return "crossing";
        const float t=std::clamp(delta.dot(along)/(len*len),0.f,1.f);
        height=std::abs(delta.z-t*along.z);
        distance=std::hypot(delta.x-t*along.x,delta.y-t*along.y);
        if (height>2.65f) return "different level";
        const float edge=std::min(16.f,2.f+2.35f*(lanesA+lanesB));
        return distance>edge ? "beside road" : nullptr;
    }
    bool highway() const {
        return (flagsA&flagsB&freeway)!=0 && ((flagsA|flagsB)&other)==0;
    }
};
} // namespace way
