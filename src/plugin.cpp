#include "runtime.hpp"

namespace way {
static Runtime app;
static void releasePriority() {
    __try { app.priority.finish(app.hook,app.routes,app.now,"script stopped"); }
    __except(EXCEPTION_EXECUTE_HANDLER) { app.hook.log("MakeWay: traffic cleanup deferred to reload."); }
}
static DWORD tick(bool first) {
    __try {
        if (first && !app.start()) return INFINITE;
        return app.step();
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        app.hook.log("MakeWay: unexpected traffic state. Disabled until reload.");
        return INFINITE;
    }
}
static void run() {
    DWORD delay=tick(true);
    while (delay!=INFINITE) {
        app.hook.wait(delay);
        delay=tick(false);
    }
    releasePriority();
    for (;;) app.hook.wait(5000);
}
}

BOOL APIENTRY DllMain(HMODULE module,DWORD reason,LPVOID terminating) {
    auto& hook=way::app.hook;
    if (reason==DLL_PROCESS_ATTACH) {
        if (!hook.attach() || !modhost::sameProvider(hook.reg)) return FALSE;
        hook.reg(module,way::run);
    } else if (reason==DLL_PROCESS_DETACH && !terminating && hook.unreg) {
        hook.unreg(module);
    }
    return TRUE;
}
