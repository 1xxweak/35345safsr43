#include "scheduler.hpp"
#include <queue>
#include <mutex>

static std::queue<std::string> g_q;
static std::mutex              g_mtx;

void Scheduler::Push(std::string s) {
    std::lock_guard lock(g_mtx);
    g_q.push(std::move(s));
}
bool Scheduler::Pop(std::string& out) {
    std::lock_guard lock(g_mtx);
    if (g_q.empty()) return false;
    out = std::move(g_q.front());
    g_q.pop();
    return true;
}
void Scheduler::Clear() {
    std::lock_guard lock(g_mtx);
    while (!g_q.empty()) g_q.pop();
}
