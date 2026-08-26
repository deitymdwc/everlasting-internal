#pragma once
#include "imgui.h"
#include <string>
#include <map>

namespace MenuSystem {
    struct c_group {
        static void BeginGroup(const std::string& name, const ImVec2& sizePercent);
        static void EndGroup();
        static void SetNextSize(const ImVec2& size);
        static void PopLastSize();
    };
}
