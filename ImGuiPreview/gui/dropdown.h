#pragma once
#include "element.h"
#include "imgui.h"
#include <algorithm>
#include <string>
#include <vector>

namespace MenuSystem {
    struct c_dropdown : c_element {
        size_t m_current = 0;
        std::vector<std::string> m_items;
        bool m_use_label = true;
        bool m_open = false;
        float m_anim_height = 0.f;
        std::function<void(size_t)> m_callback;

        void setup(const std::string& label, const std::string& id,
            const std::vector<std::string>& items, size_t default_idx = 0,
            bool use_label = true) {
            m_label = label;
            m_id = id;
            m_items = items;
            m_current = default_idx;
            m_use_label = use_label;
        }

        size_t get() const { return m_current; }

        void set(size_t idx) {
            if (idx < m_items.size()) {
                bool changed = m_current != idx;
                m_current = idx;
                if (changed && m_callback) m_callback(m_current);
            }
        }

        std::string GetActiveItem() const {
            return (m_current < m_items.size()) ? m_items[m_current] : "error";
        }

        void Render() override {
            if (!ShouldShow()) return;

            constexpr float DROPDOWN_X_OFFSET = 12.f;
            constexpr float DROPDOWN_BOX_HEIGHT = 20.f;
            constexpr float DROPDOWN_SEPARATOR = 3.f;
            constexpr float DROPDOWN_ITEM_HEIGHT = 16.f;
            constexpr float DROPDOWN_ITEM_X_OFFSET = 10.f;
            constexpr float DROPDOWN_ITEM_Y_OFFSET = 2.f;
            constexpr float DROPDOWN_WIDTH = 180.f;
            constexpr float DROPDOWN_ANIM_DURATION = 0.3f;

            ImDrawList* draw_list = ImGui::GetWindowDrawList();

            ImVec2 cursor_pos = ImGui::GetCursorScreenPos();
            float width = DROPDOWN_WIDTH;

            if (!m_items.empty() && m_current >= m_items.size())
                m_current = m_items.size() - 1;

            float label_height = 0.f;
            ImVec2 draw_pos(cursor_pos.x + DROPDOWN_X_OFFSET, cursor_pos.y);

            if (m_use_label && !m_label.empty()) {
                draw_list->AddText(
                    ImVec2(draw_pos.x, draw_pos.y - 3.f),
                    IM_COL32(203, 203, 203, 255),
                    m_label.c_str()
                );
                label_height = 11.f;
                draw_pos.y += label_height;
            }
            else {
                draw_pos.y -= 3.f;
            }

            ImVec2 box_pos = draw_pos;
            ImVec2 box_size(width, DROPDOWN_BOX_HEIGHT);
            ImVec2 box_min = box_pos;
            ImVec2 box_max(box_pos.x + box_size.x, box_pos.y + box_size.y);

            ImVec2 mouse_pos = ImGui::GetMousePos();
            bool hovered = ImGui::IsMouseHoveringRect(box_min, box_max);

            if (hovered || m_open) {
                draw_list->AddRectFilledMultiColor(
                    box_min, box_max,
                    IM_COL32(41, 41, 41, 255), IM_COL32(41, 41, 41, 255),
                    IM_COL32(46, 46, 46, 255), IM_COL32(46, 46, 46, 255)
                );
            }
            else {
                draw_list->AddRectFilledMultiColor(
                    box_min, box_max,
                    IM_COL32(31, 31, 31, 255), IM_COL32(31, 31, 31, 255),
                    IM_COL32(36, 36, 36, 255), IM_COL32(36, 36, 36, 255)
                );
            }

            draw_list->AddRect(box_min, box_max, IM_COL32(10, 10, 10, 255));

            ImVec2 arrow_pos(box_pos.x + box_size.x - 9.f, box_pos.y + box_size.y - 12.f);
            for (int i = 5; i >= 2; --i) {
                int offset = 5 - i;
                int line_length = std::max(i - offset, 0);
                if (line_length > 0) {
                    draw_list->AddLine(
                        ImVec2(arrow_pos.x + offset, arrow_pos.y + offset),
                        ImVec2(arrow_pos.x + offset + line_length, arrow_pos.y + offset),
                        IM_COL32(151, 151, 151, 255)
                    );
                }
            }

            if (!m_items.empty() && m_current < m_items.size()) {
                draw_list->AddText(
                    ImVec2(box_pos.x + DROPDOWN_ITEM_X_OFFSET, box_pos.y + 4.f),
                    IM_COL32(150, 150, 150, 255),
                    m_items[m_current].c_str()
                );
            }

            float total_height = (DROPDOWN_ITEM_HEIGHT * m_items.size()) + (DROPDOWN_ITEM_Y_OFFSET * 2.f);
            float anim_speed = total_height / DROPDOWN_ANIM_DURATION;
            float frame_time = ImGui::GetIO().DeltaTime;

            if (m_open)
                m_anim_height = std::min(m_anim_height + anim_speed * frame_time, total_height);
            else
                m_anim_height = std::max(m_anim_height - anim_speed * frame_time, 0.f);

            if (m_anim_height > 0.f && !m_items.empty()) {
                ImDrawList* fg = ImGui::GetForegroundDrawList();
                ImVec2 items_pos(box_pos.x, box_pos.y + box_size.y + DROPDOWN_SEPARATOR);

                fg->AddRectFilled(items_pos, ImVec2(items_pos.x + box_size.x, items_pos.y + m_anim_height), IM_COL32(31, 31, 31, 255));
                fg->AddRect(items_pos, ImVec2(items_pos.x + box_size.x, items_pos.y + m_anim_height), IM_COL32(10, 10, 10, 255));

                fg->PushClipRect(items_pos, ImVec2(items_pos.x + box_size.x, items_pos.y + m_anim_height), true);

                for (size_t i = 0; i < m_items.size(); ++i) {
                    ImVec2 item_min(
                        items_pos.x,
                        items_pos.y + DROPDOWN_ITEM_Y_OFFSET + (i * DROPDOWN_ITEM_HEIGHT)
                    );
                    ImVec2 item_max(
                        items_pos.x + box_size.x,
                        items_pos.y + DROPDOWN_ITEM_Y_OFFSET + ((i + 1) * DROPDOWN_ITEM_HEIGHT)
                    );

                    bool item_hovered = ImGui::IsMouseHoveringRect(item_min, item_max) && m_open;

                    if (item_hovered)
                        fg->AddRectFilled(item_min, item_max, IM_COL32(41, 41, 41, 255));

                    ImU32 item_color;
                    if (i == m_current)
                        item_color = IM_COL32(153, 236, 85, 255);
                    else if (item_hovered)
                        item_color = IM_COL32(200, 200, 200, 255);
                    else
                        item_color = IM_COL32(150, 150, 150, 255);

                    fg->AddText(
                        ImVec2(items_pos.x + DROPDOWN_ITEM_X_OFFSET, items_pos.y + DROPDOWN_ITEM_Y_OFFSET + (i * DROPDOWN_ITEM_HEIGHT) + 1.f),
                        item_color,
                        m_items[i].c_str()
                    );
                }

                fg->PopClipRect();
            }

            ImGui::SetCursorScreenPos(box_pos);
            ImGui::InvisibleButton(("##dropdown_box_" + m_id).c_str(), box_size);

            if (ImGui::IsItemClicked(0))
                m_open = !m_open;

            if (m_open && m_anim_height > 0.f) {
                ImVec2 items_pos(box_pos.x, box_pos.y + box_size.y + DROPDOWN_SEPARATOR);

                for (size_t i = 0; i < m_items.size(); ++i) {
                    ImVec2 item_min(
                        items_pos.x,
                        items_pos.y + DROPDOWN_ITEM_Y_OFFSET + (i * DROPDOWN_ITEM_HEIGHT)
                    );
                    ImVec2 item_max(
                        items_pos.x + box_size.x,
                        items_pos.y + DROPDOWN_ITEM_Y_OFFSET + ((i + 1) * DROPDOWN_ITEM_HEIGHT)
                    );

                    if (ImGui::IsMouseHoveringRect(item_min, item_max) && ImGui::IsMouseClicked(0)) {
                        m_current = i;
                        m_open = false;
                        if (m_callback) m_callback(m_current);
                        break;
                    }
                }

                ImVec2 full_min = box_pos;
                ImVec2 full_max(box_pos.x + box_size.x, items_pos.y + total_height);
                if (!ImGui::IsMouseHoveringRect(full_min, full_max) && ImGui::IsMouseClicked(0))
                    m_open = false;
            }

            float element_height = (m_use_label && !m_label.empty() ? label_height : -3.f) + DROPDOWN_BOX_HEIGHT;
            if (m_open || m_anim_height > 0.f)
                element_height += DROPDOWN_SEPARATOR + m_anim_height;

            ImGui::SetCursorScreenPos(ImVec2(cursor_pos.x, cursor_pos.y + element_height + 4.f));
        }
    };
}
