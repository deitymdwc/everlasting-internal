#include "form.h"
#include "group.h"
#include "imgui.h"
#include <algorithm>
#include <string>
#include <vector>
#include <cmath>

namespace MenuSystem {
    void c_form::DrawCornerBrackets(ImDrawList* draw_list, const ImVec2& pos, const ImVec2& size, int alpha) {
        const float b_len = 12.f;
        const float thickness = 1.5f;
        ImU32 col = IM_COL32(60, 60, 60, alpha);

        draw_list->AddLine(pos, ImVec2(pos.x + b_len, pos.y), col, thickness);
        draw_list->AddLine(pos, ImVec2(pos.x, pos.y + b_len), col, thickness);
        draw_list->AddLine(ImVec2(pos.x + size.x, pos.y), ImVec2(pos.x + size.x - b_len, pos.y), col, thickness);
        draw_list->AddLine(ImVec2(pos.x + size.x, pos.y), ImVec2(pos.x + size.x, pos.y + b_len), col, thickness);
        draw_list->AddLine(ImVec2(pos.x, pos.y + size.y), ImVec2(pos.x + b_len, pos.y + size.y), col, thickness);
        draw_list->AddLine(ImVec2(pos.x, pos.y + size.y), ImVec2(pos.x, pos.y + size.y - b_len), col, thickness);
        draw_list->AddLine(ImVec2(pos.x + size.x, pos.y + size.y), ImVec2(pos.x + size.x - b_len, pos.y + size.y), col, thickness);
        draw_list->AddLine(ImVec2(pos.x + size.x, pos.y + size.y), ImVec2(pos.x + size.x, pos.y + size.y - b_len), col, thickness);
    }

    void c_form::DrawBackground(ImDrawList* draw_list, const ImVec2& pos, const ImVec2& size, int alpha) {
        ImVec2 p_min = pos;
        ImVec2 p_max = ImVec2(pos.x + size.x, pos.y + size.y);

        draw_list->AddRectFilled(p_min, p_max, IM_COL32(12, 12, 12, alpha));

        static const int border_colors[][3] = {
            {60,60,60}, {40,40,40}, {40,40,40}, {40,40,40}, {60,60,60}, {10,10,10}
        };

        for (size_t i = 0; i < 6; ++i) {
            ImVec2 border_min = ImVec2(p_min.x - (int)(i + 1), p_min.y - (int)(i + 1));
            ImVec2 border_max = ImVec2(p_max.x + (int)(i + 1), p_max.y + (int)(i + 1));
            draw_list->AddRect(border_min, border_max, IM_COL32(border_colors[i][0], border_colors[i][1], border_colors[i][2], alpha));
        }
    }

    void c_form::DrawRainbowBar(ImDrawList* draw_list, const ImVec2& pos, float width, float height, int alpha, bool dark_overlay) {
        draw_list->AddRectFilledMultiColor(
            pos, ImVec2(pos.x + width / 2.f, pos.y + height),
            IM_COL32(55, 177, 218, alpha), IM_COL32(202, 70, 205, alpha),
            IM_COL32(202, 70, 205, alpha), IM_COL32(55, 177, 218, alpha)
        );
        draw_list->AddRectFilledMultiColor(
            ImVec2(pos.x + width / 2.f, pos.y), ImVec2(pos.x + width, pos.y + height),
            IM_COL32(202, 70, 205, alpha), IM_COL32(204, 227, 53, alpha),
            IM_COL32(204, 227, 53, alpha), IM_COL32(202, 70, 205, alpha)
        );
        if (dark_overlay)
            draw_list->AddRectFilled(pos, ImVec2(pos.x + width, pos.y + height), IM_COL32(0, 0, 0, 100));
    }

    void c_form::DrawResizeHandle(ImDrawList* draw_list, const ImVec2& window_pos, const ImVec2& window_size, int alpha) {
        const float handle_size = 12.f;
        ImVec2 handle_pos(window_pos.x + window_size.x - handle_size - 2.f, window_pos.y + window_size.y - handle_size - 2.f);
        ImVec2 handle_min = handle_pos;
        ImVec2 handle_max = ImVec2(handle_pos.x + handle_size, handle_pos.y + handle_size);
        bool is_hovering = ImGui::IsMouseHoveringRect(handle_min, handle_max);
        ImU32 color = (is_hovering || m_resizing) ? IM_COL32(120, 120, 120, alpha) : IM_COL32(80, 80, 80, alpha);

        for (int i = 0; i < 3; ++i) {
            float offset = i * 4.f;
            ImVec2 start(handle_pos.x + handle_size - offset, handle_pos.y + handle_size);
            ImVec2 end(handle_pos.x + handle_size, handle_pos.y + handle_size - offset);
            draw_list->AddLine(ImVec2(start.x + 1.f, start.y + 1.f), ImVec2(end.x + 1.f, end.y + 1.f), IM_COL32(0, 0, 0, alpha / 2), 1.5f);
            draw_list->AddLine(start, end, color, 1.5f);
        }
    }

    bool c_form::HandleResize(const ImVec2& window_pos, const ImVec2& window_size) {
        const float handle_size = 16.f;
        ImVec2 handle_min(window_pos.x + window_size.x - handle_size, window_pos.y + window_size.y - handle_size);
        ImVec2 handle_max(window_pos.x + window_size.x, window_pos.y + window_size.y);
        bool is_hovering = ImGui::IsMouseHoveringRect(handle_min, handle_max);

        if (is_hovering && ImGui::IsMouseClicked(0) && !m_resizing) {
            m_resizing = true;
            m_resize_start_pos = ImGui::GetMousePos();
            m_resize_start_size = window_size;
        }

        if (m_resizing) {
            if (ImGui::IsMouseDown(0)) {
                ImVec2 mouse_pos = ImGui::GetMousePos();
                ImVec2 delta(mouse_pos.x - m_resize_start_pos.x, mouse_pos.y - m_resize_start_pos.y);
                m_form_size.x = std::clamp(m_resize_start_size.x + delta.x, m_min_size.x, m_max_size.x);
                m_form_size.y = std::clamp(m_resize_start_size.y + delta.y, m_min_size.y, m_max_size.y);
                return true;
            }
            else {
                m_resizing = false;
            }
        }

        if (is_hovering || m_resizing)
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeNWSE);

        return m_resizing;
    }

    void c_form::DrawTabs(ImDrawList* draw_list, const ImVec2& window_pos, const ImVec2& window_size, const std::vector<Tab*>& tabs, int active_tab, int alpha, int& out_clicked_tab) {
        if (tabs.empty()) return;

        const float tab_width = 75.f;
        const float tab_height = 76.f;
        const float tab_start_y = 26.f;

        ImVec2 tabs_pos(window_pos.x, window_pos.y + tab_start_y);

        draw_list->AddRectFilled(
            ImVec2(window_pos.x, window_pos.y),
            ImVec2(window_pos.x + tab_width, window_pos.y + 4),
            IM_COL32(20, 20, 20, alpha)
        );

        DrawRainbowBar(draw_list, window_pos, window_size.x, 2.f, alpha, false);
        DrawRainbowBar(draw_list, ImVec2(window_pos.x, window_pos.y + 2.f), window_size.x, 2.f, alpha, true);

        draw_list->AddRectFilled(
            ImVec2(window_pos.x + tab_width - 2, window_pos.y + 4),
            ImVec2(window_pos.x + tab_width - 1, window_pos.y + window_size.y),
            IM_COL32(0, 0, 0, alpha)
        );
        draw_list->AddRectFilled(
            ImVec2(window_pos.x + tab_width - 1, window_pos.y + 4),
            ImVec2(window_pos.x + tab_width, window_pos.y + window_size.y),
            IM_COL32(48, 48, 48, alpha)
        );

        ImU32 inactive_color = IM_COL32(90, 90, 90, alpha);
        ImU32 hover_color = IM_COL32(150, 150, 150, alpha);

        for (size_t i = 0; i < tabs.size(); ++i) {
            const auto& t = tabs[i];
            bool is_active = (static_cast<int>(i) == active_tab);
            bool is_below_active = (static_cast<int>(i) == active_tab + 1);

            ImVec2 tab_pos(tabs_pos.x, tabs_pos.y + (tab_height * i));
            ImVec2 tab_size(tab_width, tab_height);

            if (is_active) {
                draw_list->AddRectFilled(tab_pos, ImVec2(tab_pos.x + tab_size.x, tab_pos.y + tab_size.y), IM_COL32(20, 20, 20, alpha));
                draw_list->AddRectFilled(ImVec2(tab_pos.x, tab_pos.y - 1), ImVec2(tab_pos.x + tab_width - 2, tab_pos.y), IM_COL32(0, 0, 0, alpha));
                draw_list->AddRectFilled(ImVec2(tab_pos.x, tab_pos.y), ImVec2(tab_pos.x + tab_width, tab_pos.y + 1), IM_COL32(48, 48, 48, alpha));
                draw_list->AddRectFilled(ImVec2(tab_pos.x, tab_pos.y + tab_size.y), ImVec2(tab_pos.x + tab_width, tab_pos.y + tab_size.y + 1), IM_COL32(48, 48, 48, alpha));
                draw_list->AddRectFilled(ImVec2(tab_pos.x, tab_pos.y + tab_size.y + 1), ImVec2(tab_pos.x + tab_width - 2, tab_pos.y + tab_size.y + 2), IM_COL32(0, 0, 0, alpha));
            }
            else {
                float actual_height = is_below_active ? tab_height - 3 : tab_height;
                draw_list->AddRectFilled(
                    ImVec2(tab_pos.x, tab_pos.y + 1),
                    ImVec2(tab_pos.x + tab_width - 2, tab_pos.y + actual_height),
                    IM_COL32(12, 12, 12, alpha)
                );
            }

            ImU32 text_color = is_active ? IM_COL32(210, 210, 210, alpha) : inactive_color;

            if (!is_active && ImGui::IsMouseHoveringRect(tab_pos, ImVec2(tab_pos.x + tab_size.x, tab_pos.y + tab_size.y))) {
                text_color = hover_color;
                if (ImGui::IsMouseClicked(0))
                    out_clicked_tab = static_cast<int>(i);
            }

            const std::string& icon_char = t->GetIcon();
            if (!icon_char.empty()) {
                const float icon_font_size = 48.f;
                ImFont* icon_font = ImGui::GetIO().Fonts->Fonts[2];
                ImVec2 icon_size = icon_font->CalcTextSizeA(icon_font_size, FLT_MAX, 0.0f, icon_char.c_str());

                ImVec2 icon_pos(
                    tab_pos.x + (tab_width / 2.f) - (icon_size.x / 2.f),
                    tab_pos.y + (tab_height / 2.f) - (icon_size.y / 2.f)
                );

                for (int s = 3; s >= 1; --s) {
                    float off = s * 0.4f;
                    float a = (alpha / 3) / (float)s;
                    draw_list->AddText(icon_font, icon_font_size, ImVec2(icon_pos.x + off, icon_pos.y + off), IM_COL32(0, 0, 0, (int)a), icon_char.c_str());
                }
                draw_list->AddText(icon_font, icon_font_size, icon_pos, text_color, icon_char.c_str());
            }
            else {
                const std::string& title = t->GetTitle();
                ImVec2 text_size = ImGui::CalcTextSize(title.c_str());
                ImVec2 text_pos(
                    tab_pos.x + (tab_width / 2.f) - (text_size.x / 2.f),
                    tab_pos.y + (tab_height / 2.f) - (text_size.y / 2.f)
                );
                draw_list->AddText(ImVec2(text_pos.x + 1.f, text_pos.y + 1.f), IM_COL32(0, 0, 0, alpha / 3), title.c_str());
                draw_list->AddText(text_pos, text_color, title.c_str());
            }
        }

        float last_tab_bottom = tabs_pos.y + (tab_height * tabs.size()) + 1;
        float remaining_height = (window_pos.y + window_size.y) - last_tab_bottom;
        if (remaining_height > 0) {
            draw_list->AddRectFilled(
                ImVec2(tabs_pos.x, last_tab_bottom),
                ImVec2(tabs_pos.x + tab_width - 2, window_pos.y + window_size.y),
                IM_COL32(12, 12, 12, alpha)
            );
        }
    }

    void c_form::DrawElementsArea(ImDrawList* draw_list, const ImVec2& window_pos, const ImVec2& window_size, Tab* active_tab, int alpha) {
        if (!active_tab) return;

        const float sidebar_width = 75.f;
        const float content_start_x = sidebar_width + 12.f;
        const float content_margin_top = 14.f;
        const float content_margin_bottom = 14.f;
        const float content_margin_right = 10.f;

        ImVec2 el_pos(window_pos.x + content_start_x, window_pos.y + content_margin_top);
        ImVec2 el_size(window_size.x - content_start_x - content_margin_right, window_size.y - content_margin_top);

        size_t col_count = std::max<size_t>(1, active_tab->GetColumnCount());
        float column_spacing = 16.f;
        float column_padding = 8.f;
        float available_width = el_size.x - (column_padding * 2.f) - column_spacing * (float)(col_count - 1);
        float base_column_width = available_width / (float)col_count;
        float full_height = el_size.y - content_margin_bottom;

        std::vector<float> column_x(col_count, 0.f);
        for (size_t i = 0; i < col_count; ++i) {
            column_x[i] = el_pos.x + column_padding + i * (base_column_width + column_spacing);
        }

        for (size_t i = 0; i < col_count; ++i) {
            ImVec2 col_pos(column_x[i], el_pos.y);
            ImVec2 col_size(base_column_width, full_height);

            draw_list->AddRectFilled(col_pos, ImVec2(col_pos.x + col_size.x, col_pos.y + col_size.y), IM_COL32(17, 17, 17, alpha));

            const std::string& title = active_tab->GetColumnTitle(i);
            std::string group_name = title.empty()
                ? "##col" + std::to_string(i)
                : title + "##col" + std::to_string(i);

            ImGui::SetCursorPos(ImVec2(col_pos.x - window_pos.x, col_pos.y - window_pos.y));
            c_group::SetNextSize(col_size);
            c_group::BeginGroup(group_name, ImVec2(100.f, 100.f));

            const auto& elems = active_tab->GetElements((int)i);
            for (auto* elem : elems) {
                if (!elem || !elem->ShouldShow()) continue;
                ImGui::Spacing();
                elem->Render();
            }

            c_group::EndGroup();
            c_group::PopLastSize();
        }
    }

    void c_form::Render() {
        if (!m_open) return;

        static float opacity = 0.f;
        constexpr float frequency = 1.f / 0.5f;
        float step = frequency * ImGui::GetIO().DeltaTime;

        if (m_open) { opacity += step; if (opacity > 1.f) opacity = 1.f; }
        else { opacity -= step; if (opacity < 0.f) opacity = 0.f; }

        int alpha = static_cast<int>(0xff * opacity);
        if (alpha <= 0) return;

        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, opacity);
        ImGui::SetNextWindowSize(m_form_size, ImGuiCond_Always);

        ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoBackground;

        if (m_resizing) flags |= ImGuiWindowFlags_NoMove;

        if (ImGui::Begin("##form", &m_open, flags)) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            ImVec2 window_pos = ImGui::GetWindowPos();
            ImVec2 window_size = m_form_size;

            HandleResize(window_pos, window_size);

            DrawBackground(draw_list, window_pos, window_size, alpha);

            ImVec2 border_min(window_pos.x - 7, window_pos.y - 7);
            ImVec2 border_max(window_pos.x + window_size.x + 7, window_pos.y + window_size.y + 7);
            draw_list->AddRect(border_min, border_max, IM_COL32(0, 0, 0, alpha), 0.0f, 0, 1.0f);

            DrawCornerBrackets(draw_list, window_pos, window_size, alpha);

            int clicked_tab = -1;
            DrawTabs(draw_list, window_pos, window_size, m_tabs, m_active_tab, alpha, clicked_tab);

            if (clicked_tab >= 0 && clicked_tab < static_cast<int>(m_tabs.size()))
                m_active_tab = clicked_tab;

            Tab* active_tab_ptr = (m_active_tab >= 0 && m_active_tab < static_cast<int>(m_tabs.size()))
                ? m_tabs[m_active_tab] : nullptr;

            DrawElementsArea(draw_list, window_pos, window_size, active_tab_ptr, alpha);
            DrawResizeHandle(draw_list, window_pos, window_size, alpha);
        }
        ImGui::End();
        ImGui::PopStyleVar();
    }
}
