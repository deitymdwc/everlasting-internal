#pragma once
#include "tab.h"
#include "imgui.h"
#include <vector>

namespace MenuSystem {
    struct c_form {
        int m_active_tab = 0;
        bool m_open = true;
        ImVec2 m_form_size = ImVec2(720.f, 540.f);
        ImVec2 m_min_size = ImVec2(500.f, 380.f);
        ImVec2 m_max_size = ImVec2(1200.f, 900.f);
        bool m_resizing = false;
        ImVec2 m_resize_start_pos = ImVec2(50, 50);
        ImVec2 m_resize_start_size = ImVec2(0, 0);

        std::vector<Tab*> m_tabs{};

        ~c_form() { for (auto* tab : m_tabs) delete tab; }

        void RegisterTab(Tab* tab) { m_tabs.push_back(tab); }
        ImVec2 GetSize() const { return m_form_size; }
        bool IsOpen() const { return m_open; }
        void Toggle() { m_open = !m_open; }

        static void DrawCornerBrackets(ImDrawList* draw_list, const ImVec2& pos, const ImVec2& size, int alpha);
        static void DrawBackground(ImDrawList* draw_list, const ImVec2& pos, const ImVec2& size, int alpha);
        static void DrawRainbowBar(ImDrawList* draw_list, const ImVec2& pos, float width, float height, int alpha, bool dark_overlay);
        void DrawResizeHandle(ImDrawList* draw_list, const ImVec2& window_pos, const ImVec2& window_size, int alpha);
        bool HandleResize(const ImVec2& window_pos, const ImVec2& window_size);
        static void DrawTabs(ImDrawList* draw_list, const ImVec2& window_pos, const ImVec2& window_size, const std::vector<Tab*>& tabs, int active_tab, int alpha, int& out_clicked_tab);
        static void DrawElementsArea(ImDrawList* draw_list, const ImVec2& window_pos, const ImVec2& window_size, Tab* active_tab, int alpha);
        void Render();
    };
}
