#include <libultraship.h>

#include <fast/interpreter.h>
#include "Engine.h"
#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#endif
#if defined(__EMSCRIPTEN__) || defined(__IOS__)
#include <SDL2/SDL.h>
#endif
#ifdef __IOS__
#include "ShipCompat.h"
#include <ship/window/Window.h>
#endif
#ifdef __EMSCRIPTEN__
#include "port/web/WebUtils.h"
#endif
#ifdef __ANDROID__
// The packaged game data is unpacked before this process starts rather than
// from here: extracting the ROM needs config.yml and assets/ymls already on
// disk. See android/app/src/main/java/com/ghostship/android/GameAssets.kt.
#include <SDL2/SDL_main.h>
#endif

extern "C" {
#include "audio/external.h"
#include "game/game_init.h"
#include "sm64.h"
}

extern "C" void alloc_pool(void) {
    static u64 pool[1024 * 1024 * 4];
    main_pool_init(pool, pool + sizeof(pool) / sizeof(pool[0]));
    gEffectsMemoryPool = mem_pool_init(0x4000, MEMORY_POOL_LEFT);
}

extern "C" void exec_display_list(SPTask* spTask) {
    GameEngine::ProcessGfxCommands((Gfx*)spTask->task.t.data_ptr);
}

void push_frame() {
    GameEngine::StartAudioFrame();
    GameEngine::EndAudioFrame();
    GameEngine::Instance->StartFrame();
    thread5_iteration();
#ifdef __EMSCRIPTEN__
    static uint32_t lastSync = 0;
    const uint32_t now = SDL_GetTicks();
    if (now - lastSync > 5000) {
        lastSync = now;
        WebCache_Save();
    }
#endif
}

#if defined(__APPLE__) && !defined(__IOS__)
#include <execinfo.h>
#include <csignal>
static void GhostshipCrashTrace(int sig) {
    void* frames[64];
    int n = backtrace(frames, 64);
    backtrace_symbols_fd(frames, n, 2);
    _exit(128 + sig);
}
#endif

#ifdef _WIN32
int SDL_main(int argc, char** argv) {
#else
int main(int argc, char* argv[]) {
#endif
#if defined(__APPLE__) && !defined(__IOS__)
    // Disable the macOS "press and hold" accent/diacritic popup for this app. SDL keeps a Cocoa text
    // input context active, so holding a movement key is interpreted as holding a letter key in a text
    // field, and macOS shows the accent picker instead of repeating it. Per-app equivalent of
    // `defaults write -app <App> ApplePressAndHoldEnabled -bool false`; key repeat still works.
    CFPreferencesSetAppValue(CFSTR("ApplePressAndHoldEnabled"), kCFBooleanFalse, kCFPreferencesCurrentApplication);
    CFPreferencesAppSynchronize(kCFPreferencesCurrentApplication);
    signal(SIGSEGV, GhostshipCrashTrace);
    signal(SIGBUS, GhostshipCrashTrace);
#endif
#ifdef __EMSCRIPTEN__
    WebCache_Mount("/storage");
    WebCache_Load();
#endif
    GameEngine::Create(argc, argv);
    alloc_pool();
    audio_init();
    sound_init();
    thread5_game_loop();
    while (WindowIsRunning()) {
#ifdef __IOS__
        // Keep draining events so backgrounded apps can still resume or exit.
        ShipCompat::GetWindow()->HandleEvents();
        GameEngine::SyncIOSAudioOutput();
        if (!WindowIsRunning() || GameEngine::IsIOSTerminating()) {
            break;
        }
        if (!GameEngine::IsIOSActive()) {
            SDL_Delay(25);
            continue;
        }
#endif
        push_frame();
    }
    GameEngine::Instance->Destroy();
#ifdef __EMSCRIPTEN__
    // Destroy() wrote the config; the periodic sync in push_frame() has stopped, so push it to
    // browser storage now or the last fullscreen/window state is lost on the next visit. Not
    // awaited: the write finishes in the page after the runtime exits.
    WebCache_SaveNoWait();
#endif
    return 0;
}