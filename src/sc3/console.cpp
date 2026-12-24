// Chaos Theory's console: commands reach the engine's Exec. The level select has no list for it yet.
#include "game/console.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <mutex>

#include "xdk/hle.h"

using namespace kernel;

namespace {

// UGameEngine::Exec(const TCHAR* cmd, FOutputDevice& ar), thiscall on its FExec base at engine +0x28
constexpr uint32_t kEngineExec = 0x16A7A6, kEngineFExec = 0x28;
// the pointer to an output device that drops what it gets
constexpr uint32_t kNullOutput = 0x527CE0;
constexpr size_t kMaxChars = 200;

std::mutex g_lock;
std::vector<std::string> g_queue;

// SCDA_CONSOLE="<seconds>:<command>;<seconds>:<command>": a test run's commands, by the time since the first call
void TimedCommands() {
    static std::string rest = [] {
        const char* e = std::getenv("SCDA_CONSOLE");
        return std::string(e ? e : "");
    }();
    if (rest.empty()) return;
    static const auto start = std::chrono::steady_clock::now();
    if (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() < std::atof(rest.c_str())) return;
    size_t end = std::min(rest.find(';'), rest.size()), colon = rest.find(':');
    if (colon < end) game::QueueCommand(rest.substr(colon + 1, end - colon - 1), game::Route::Engine);
    rest.erase(0, std::min(end + 1, rest.size()));
#ifndef _WIN32
    setenv("SCDA_CONSOLE", rest.c_str(), 1);  // the game starts itself anew for a level opened from its menus
#endif
}

}  // namespace

namespace game {

void QueueCommand(std::string command, Route) {
    std::lock_guard lock(g_lock);
    g_queue.push_back(std::move(command));
}

void RunCommands(X86Context& ctx, uint32_t engine, uint32_t) {
    TimedCommands();
    std::vector<std::string> commands;
    {
        std::lock_guard lock(g_lock);
        commands.swap(g_queue);
    }
    uint32_t esp = ctx.esp;
    for (const std::string& command : commands) {
        // the wide string goes below the stack pointer, the call below it
        uint32_t text = (esp - 0x40 - uint32_t(kMaxChars + 1) * 2) & ~0xFu;
        size_t n = std::min(command.size(), kMaxChars);
        for (size_t i = 0; i < n; i++) W16(text + uint32_t(i) * 2, uint8_t(command[i]));
        W16(text + uint32_t(n) * 2, 0);
        ctx.esp = text - 0x10;
        ctx.ecx = engine + kEngineFExec;
        uint32_t handled = CallGuest(ctx, kEngineExec, {text, R32(kNullOutput)});
        LOGR("console: %s%s", command.c_str(), handled ? "" : " (unrecognized)");
        ctx.esp = esp;
    }
}

std::vector<std::string> TakeOutput() { return {}; }
const std::vector<LevelList>& Levels() {
    static const std::vector<LevelList> none;
    return none;
}

}  // namespace game
