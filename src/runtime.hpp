#pragma once
#include "priority.hpp"

namespace way {
struct Runtime {
    Hook hook{};
    Routes routes{};
    Settings settings{};
    Priority priority{};
    U32 now{}, lastLog{}, lastCheck{};
    bool logged{}, refused{};

    bool start() {
        settings=hook.settings();
        if (hook.build()!=layout::build || !routes.attach(reinterpret_cast<Addr>(hook.image()))) {
            hook.log("MakeWay: unsupported build. Requires GTA VI 1.0.2.1 (1794606036). Disabled.");
            return false;
        }
        if (hook.has(id::priority) && hook.has(id::exists) && hook.has(id::isVehicle))
            Priority::recover(hook,routes);
        if (!settings.enabled || !settings.trafficPriority) {
            hook.log("MakeWay: disabled in MakeWay.ini.");
            return false;
        }
        for (auto native:id::required) {
            if (hook.has(native)) continue;
            char msg[100];
            std::snprintf(msg,sizeof(msg),"MakeWay: missing native %016llX. Disabled.",native);
            hook.log(msg);
            return false;
        }
        hook.log("MakeWay 1.0.1: ready. Highway only, driver horn audio required.");
        return true;
    }

    void report(const char* why,const Car& me,const Road& road) {
        if (why && logged && now-lastLog<(settings.diagnostics?1000u:5000u)) return;
        char line[210];
        std::snprintf(line,sizeof(line),
            "MakeWay: %s (%s). Link flags %03X/%03X, lanes %u/%u, lateral distance %.1f m, height difference %.1f m.",
            why?why:"highway priority on, AI flag confirmed",me.motorcycle?"motorcycle":"car",
            road.flagsA,road.flagsB,road.lanesA,road.lanesB,road.distance,road.height);
        hook.log(line);
        lastLog=now;
        logged=true;
    }

    DWORD step() {
        const bool down=hook.yes(id::pressed,0,id::horn);
        if (!down) {
            // No timer, nearby car or lane request can extend a honk.
            if (priority.active()) {
                now=hook.get(id::timer);
                priority.finish(hook,routes,now,"horn released");
            }
            logged=refused=false;
            return 0;
        }
        if (hook.build()!=layout::build || reinterpret_cast<Addr>(hook.image())!=routes.base)
            return INFINITE;
        now=hook.get(id::timer);
        Car me{};
        Road road{};
        const char* why=hook.playerBlock(me);
        if (priority.active() && me.id!=priority.owner) {
            priority.finish(hook,routes,now,"vehicle changed");
            refused=false;
        }
        if (!why) why=hook.roadBlock(me,road);
        // Check every tick, including transitions between horn and boost
        // without a button release. Never latch a past honk for a new one.
        if (!why && !routes.playerHorn(me.id)) {
            priority.finish(hook,routes,now,"driver horn inactive");
            if (settings.diagnostics) report("driver horn inactive",me,road);
            refused=false;
            return 0;
        }
        if (why) {
            priority.finish(hook,routes,now,why);
            report(why,me,road);
            refused=false;
        } else if (!priority.active() && !refused) {
            const char* result=priority.begin(hook,routes,me,now);
            report(result,me,road);
            refused=result!=nullptr;
            lastCheck=now;
        } else if (now-lastCheck>=500) {
            // If the game rebuilt the AI component, re-evaluate ownership
            // while the player still holds the horn on a qualifying road.
            lastCheck=now;
            if (priority.active() && routes.priorityState(priority.owner)==Routes::PriorityState::Off)
                priority.finish(hook,routes,now,"AI reset");
            refused=false;
        }
        return 0;
    }
};
} // namespace way
