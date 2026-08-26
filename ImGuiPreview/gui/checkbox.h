#pragma once
#include "element.h"
#include "imgui.h"

namespace MenuSystem {
    struct c_checkbox : c_element {
        bool m_value = false;
        std::function<void(bool)> m_callback;

        void setup(const std::string& label, const std::string& id, bool default_val = false) {
            m_label = label;
            m_id = id;
            m_value = default_val;
        }

        void set(bool val) {
            m_value = val;
            if (m_callback) m_callback(m_value);
        }

        bool get() const { return m_value; }

        void Render() override {
            if (!ShouldShow()) return;

            constexpr float checkbox_size = 8.0f;
            constexpr float label_offset = 12.0f;

            ImVec2 pos = ImGui::GetCursorScreenPos();
            ImVec2 label_size = ImGui::CalcTextSize(m_label.c_str());

            float total_w = checkbox_size + label_offset + label_size.x;
            float total_h = checkbox_size;

            ImGui::Dummy(ImVec2(total_w, total_h));

            ImVec2 box_min = pos;
            ImVec2 box_max(pos.x + checkbox_size, pos.y + checkbox_size);

            bool hovered = ImGui::IsMouseHoveringRect(box_min, box_max);

            if (hovered && ImGui::IsMouseClicked(0)) {
                m_value = !m_value;
                if (m_callback) m_callback(m_value);
            }

            ImDrawList* draw_list = ImGui::GetWindowDrawList();

            draw_list->AddRect(box_min, box_max, IM_COL32(0, 0, 0, 255));
            draw_list->AddRect(
                ImVec2(box_min.x + 1, box_min.y + 1),
                ImVec2(box_max.x - 1, box_max.y - 1),
                IM_COL32(0, 0, 0, 255)
            );

            const ImVec2 inner_min(box_min.x + 1, box_min.y + 1);
            const ImVec2 inner_max(box_max.x - 1, box_max.y - 1);

            if (m_value) {
                draw_list->AddRectFilled(inner_min, inner_max, IM_COL32(153, 236, 85, 255));
                draw_list->AddRectFilledMultiColor(
                    inner_min, inner_max,
                    IM_COL32(50, 50, 35, 0), IM_COL32(50, 50, 35, 0),
                    IM_COL32(50, 50, 35, 150), IM_COL32(50, 50, 35, 150)
                );
            }
            else {
                draw_list->AddRectFilledMultiColor(
                    inner_min, inner_max,
                    IM_COL32(75, 75, 75, 255), IM_COL32(75, 75, 75, 255),
                    IM_COL32(50, 50, 50, 255), IM_COL32(50, 50, 50, 255)
                );
            }

            draw_list->AddText(
                ImVec2(pos.x + checkbox_size + label_offset - 8, pos.y - 3),
                IM_COL32(205, 205, 205, 255),
                m_label.c_str()
            );
        }
    };
}
