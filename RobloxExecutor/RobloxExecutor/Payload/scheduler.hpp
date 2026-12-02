#pragma once
#include <string>

namespace Scheduler {
    void Push(std::string script);
    bool Pop(std::string& out);
    void Clear();
}
