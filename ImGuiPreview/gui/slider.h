#pragma once
#include "element.h"
#include "imgui.h"
#include <algorithm>
#include <string>
#include <cstdio>

namespace MenuSystem {
    struct c_slider : c_element {
        float m_value = 0.f;
        float m_min = 0.f;
        float m_max = 100.f;
        float m_step = 1.f;
        int m_precision = 0;
        bool m_use_label = true;
        std::string m_suffix;
        std::function<void(float)> m_callback;

        void setup(const std::string& label, const std::string& id,
            float min, float max, bool use_label = true,
            int precision = 0, float default_val = 0.f,
            float step = 1.f, const std::string& suffix = "") {
            m_label = label;
            m_id = id;
            m_min = min;
            m_max = max;
            m_value = default_val;
            m_precision = precision;
            m_step = step;
            m_suffix = suffix;
            m_use_label = use_label;
        }

        void set(float val) {
            bool changed = val != m_value;
            m_value = std::clamp(val, m_min, m_max);
            if (changed && m_callback) m_callback(m_value);
        }

        float get() const { return m_value; }

        void Render() override {
            if (!ShouldShow()) return;

            constexpr float SLIDER_HEIGHT = 8.f;
            constexpr float SLIDER_LEFT_PADDING = 12.f;
            constexpr float SLIDER_MAX_WIDTH = 180.f;
            constexpr float SLIDER_BUTTON_SIZE = 9.f;
            constexpr float SLIDER_BUTTON_GAP = 3.f;
            constexpr float LABEL_BOTTOM_MARGIN = 4.f;
            constexpr float ELEMENT_BOTTOM_PADDING = 6.f;

            ImDrawList* draw_list = ImGui::GetWindowDrawList();

            bool has_visible_label = m_use_label && !m_label.empty();

            ImVec2 cursor_pos = ImGui::GetCursorScreenPos();
            float slider_width = SLIDER_MAX_WIDTH;

            float total_height = 0.f;
            if (has_visible_label)
                total_height += ImGui::GetTextLineHeight() + LABEL_BOTTOM_MARGIN;
            total_height += SLIDER_HEIGHT;
            total_height += ELEMENT_BOTTOM_PADDING;

            ImGui::Dummy(ImVec2(slider_width + SLIDER_LEFT_PADDING, total_height));

            float current_y = cursor_pos.y;
            float draw_x = cursor_pos.x + SLIDER_LEFT_PADDING;

            if (has_visible_label) {
                draw_list->AddText(
                    ImVec2(draw_x, current_y),
                    IM_COL32(203, 203, 203, 255),
                    m_label.c_str()
                );
                current_y += ImGui::GetTextLineHeight() + LABEL_BOTTOM_MARGIN;
            }

            ImVec2 slider_pos(draw_x, current_y);
            ImVec2 slider_size(slider_width, SLIDER_HEIGHT);
            ImVec2 slider_min = slider_pos;
            ImVec2 slider_max(slider_pos.x + slider_size.x, slider_pos.y + slider_size.y);

            ImVec2 mouse_pos = ImGui::GetMousePos();
            bool hovered = ImGui::IsMouseHoveringRect(slider_min, slider_max);

            ImU32 bg_top = hovered ? IM_COL32(57, 57, 57, 255) : IM_COL32(52, 52, 52, 255);
            ImU32 bg_bottom = hovered ? IM_COL32(73, 73, 73, 255) : IM_COL32(68, 68, 68, 255);

            draw_list->AddRectFilledMultiColor(
                ImVec2(slider_pos.x + 1, slider_pos.y + 1),
                ImVec2(slider_pos.x + slider_size.x - 1, slider_pos.y + slider_size.y - 1),
                bg_top, bg_top, bg_bottom, bg_bottom
            );

            float fill_ratio = (m_max - m_min == 0.f) ? 0.f : (m_value - m_min) / (m_max - m_min);
            float fill_width = fill_ratio * slider_size.x;

            if (fill_width > 1.f) {
                ImU32 accent_top = IM_COL32(153, 236, 85, 255);
                ImU32 accent_bottom = IM_COL32(114, 177, 63, 255);

                draw_list->AddRectFilledMultiColor(
                    ImVec2(slider_pos.x + 1, slider_pos.y + 1),
                    ImVec2(slider_pos.x + fill_width, slider_pos.y + slider_size.y - 1),
                    accent_top, accent_top, accent_bottom, accent_bottom
                );
            }

            draw_list->AddRect(
                slider_pos,
                ImVec2(slider_pos.x + slider_size.x, slider_pos.y + slider_size.y),
                IM_COL32(10, 10, 10, 255)
            );

            {
                float btn_y = slider_pos.y + (slider_size.y * 0.5f);
                float btn_x = slider_pos.x - SLIDER_BUTTON_GAP - 3.f;
                bool can_decrement = m_value > m_min;
                int btn_color = can_decrement ? 100 : 45;

                draw_list->AddLine(
                    ImVec2(btn_x - 3.f, btn_y),
                    ImVec2(btn_x, btn_y),
                    IM_COL32(btn_color, btn_color, btn_color, 255)
                );

                if (can_decrement) {
                    ImVec2 dec_min(slider_pos.x - SLIDER_BUTTON_SIZE, slider_pos.y);
                    ImVec2 dec_max(slider_pos.x, slider_pos.y + slider_size.y);
                    if (ImGui::IsMouseHoveringRect(dec_min, dec_max) && ImGui::IsMouseClicked(0)) {
                        m_value = std::clamp(m_value - m_step, m_min, m_max);
                        if (m_callback) m_callback(m_value);
                    }
                }
            }

            {
                float btn_y = slider_pos.y + (slider_size.y * 0.5f);
                float btn_x = slider_pos.x + slider_size.x + SLIDER_BUTTON_GAP;
                bool can_increment = m_value < m_max;
                int btn_color = can_increment ? 100 : 45;

                draw_list->AddLine(
                    ImVec2(btn_x, btn_y),
                    ImVec2(btn_x + 3.f, btn_y),
                    IM_COL32(btn_color, btn_color, btn_color, 255)
                );
                draw_list->AddLine(
                    ImVec2(btn_x + 1.5f, btn_y - 1.5f),
                    ImVec2(btn_x + 1.5f, btn_y + 1.5f),
                    IM_COL32(btn_color, btn_color, btn_color, 255)
                );

                if (can_increment) {
                    ImVec2 inc_min(slider_pos.x + slider_size.x, slider_pos.y);
                    ImVec2 inc_max(slider_pos.x + slider_size.x + SLIDER_BUTTON_SIZE, slider_pos.y + slider_size.y);
                    if (ImGui::IsMouseHoveringRect(inc_min, inc_max) && ImGui::IsMouseClicked(0)) {
                        m_value = std::clamp(m_value + m_step, m_min, m_max);
                        if (m_callback) m_callback(m_value);
                    }
                }
            }

            char buffer[32];
            if (m_precision > 0)
                snprintf(buffer, sizeof(buffer), "%.*f", m_precision, m_value);
            else
                snprintf(buffer, sizeof(buffer), "%.0f", m_value);
            std::string value_str = buffer;
            if (!m_suffix.empty()) value_str += m_suffix;

            ImVec2 text_size = ImGui::CalcTextSize(value_str.c_str());
            float value_x = slider_pos.x + fill_width - (text_size.x * 0.5f);
            value_x = std::clamp(value_x, slider_pos.x + 2.f, slider_pos.x + slider_size.x - text_size.x - 2.f);
            float value_y = slider_pos.y + (slider_size.y - text_size.y) * 0.5f + 5.f;

            draw_list->AddText(
                ImVec2(value_x + 1.f, value_y + 1.f),
                IM_COL32(0, 0, 0, 127),
                value_str.c_str()
            );
            draw_list->AddText(
                ImVec2(value_x, value_y),
                IM_COL32(203, 203, 203, 255),
                value_str.c_str()
            );

            ImGui::SetCursorScreenPos(slider_pos);
            ImGui::InvisibleButton(("##slider_drag_" + m_id).c_str(), slider_size);

            if (ImGui::IsItemActive()) {
                float offset = std::clamp(mouse_pos.x - slider_pos.x, 0.f, slider_size.x);
                float updated = (m_max - m_min == 0.f) ? m_min : m_min + offset * (m_max - m_min) / slider_size.x;
                if (m_step > 0.f) updated = std::round(updated / m_step) * m_step;
                updated = std::clamp(updated, m_min, m_max);
                if (updated != m_value) {
                    m_value = updated;
                    if (m_callback) m_callback(m_value);
                }
            }

            ImGui::SetCursorScreenPos(ImVec2(cursor_pos.x, cursor_pos.y + total_height));
        }
    };
}
