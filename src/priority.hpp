#pragma once
#include "vice.hpp"

namespace way {
// Only the player vehicle receives the native traffic priority flag.
struct Priority {
    using State=Routes::PriorityState;
    Entity owner{};
    U32 started{};
    bool active() const { return static_cast<bool>(owner); }

    // ViceHook unloads a script without a final script tick. Leave just
    // the two-cell vehicle reference in this process for the next load.
    // Never call game natives from DllMain under the Windows loader lock.
    static void key(wchar_t (&name)[48]) {
        swprintf_s(name,L"MakeWay_OwnedPriority_%lu",GetCurrentProcessId());
    }
    static bool remember(Entity e) {
        wchar_t name[48]{}, value[36]{};
        key(name);
        if (!e) return SetEnvironmentVariableW(name,nullptr)!=FALSE;
        swprintf_s(value,L"%016llX-%016llX",e.a,e.b);
        return SetEnvironmentVariableW(name,value)!=FALSE;
    }
    static Entity previous() {
        wchar_t name[48]{}, value[36]{};
        key(name);
        Entity e{};
        if (GetEnvironmentVariableW(name,value,36)==33 &&
            swscanf_s(value,L"%16llx-%16llx",&e.a,&e.b)==2) return e;
        return {};
    }

    static void recover(const Hook& h,const Routes& routes) {
        const Entity car=previous();
        if (!car) return;
        if (h.exists(car) && h.yes(id::isVehicle,car) && routes.priorityState(car)!=State::Off) {
            h.get(id::priority,car,0);
            if (routes.priorityState(car)==State::On) {
                h.log("MakeWay: previous traffic request still active. Will check at the next reload.");
                return;
            }
            h.log("MakeWay: released the previous traffic request after reload.");
        }
        remember({});
    }

    void finish(const Hook& h,const Routes& routes,U32 now,const char* why) {
        if (!active()) return;
        bool reset=true;
        if (h.exists(owner) && h.yes(id::isVehicle,owner)) {
            h.get(id::priority,owner,0);
            reset=routes.priorityState(owner)!=State::On;
        }
        // A failed reset keeps the ownership marker for the next reload.
        if (reset) remember({});
        owner={};
        char line[160];
        std::snprintf(line,sizeof(line),"MakeWay: priority %s after %u ms (%s).",
                      reset?"off":"reset pending",now-started,why);
        h.log(line);
    }

    const char* begin(const Hook& h,const Routes& routes,const Car& me,U32 now) {
        if (active()) return nullptr;
        if (previous()) return "pending priority recovery";
        const State initial=routes.priorityState(me.id);
        if (initial==State::On) return "existing traffic priority";
        if (initial!=State::Off) return "vehicle AI unavailable";
        if (!remember(me.id)) return "reload tracking unavailable";
        owner=me.id;
        started=now;
        h.get(id::priority,owner,1);
        if (routes.priorityState(owner)!=State::On) {
            finish(h,routes,now,"AI flag not confirmed");
            return "AI flag not confirmed";
        }
        return nullptr;
    }
};
} // namespace way
