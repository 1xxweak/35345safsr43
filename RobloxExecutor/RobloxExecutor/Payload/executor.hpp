#pragma once
#include <string>

namespace Executor {
    bool Init();
    void Shutdown();
    void Submit(const std::string& script);
    const char* LastError();
}
