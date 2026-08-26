#include "group.h"
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace MenuSystem {
    namespace {
        constexpr float GROUP_FRAME_PADDING = 2.f;
        constexpr float GROUP_CONTENT_INSET_X = 10.f;
        constexpr float GROUP_CONTENT_INSET_Y = 8.f;
        constexpr float GROUP_TITLE_OFFSET_Y = 6.f;
        constexpr float GROUP_BOTTOM_PADDING = 6.f;
        constexpr float SCROLLBAR_WIDTH = 5.f;
        constexpr float SCROLLBAR_PADDING = 4.f;
        constexpr float SCROLLBAR_THUMB_MIN = 24.f;
        constexpr float SCROLL_WHEEL_SPEED = 30.f;
        constexpr float SCROLL_SMOOTH_FACTOR = 0.15f;

        struct GroupState {
            ImVec2 frame_pos;
            ImVec2 frame_size;
            ImVec2 content_pos;
            ImVec2 content_size;
            int id = 0;
            std::string name;
            float content_height = 0.f;
            float scroll_target = 0.f;
            bool has_scrollbar = false;
            bool scrollbar_held = false;
            float grab_offset = 0.f;
        };

        struct ScrollData {
            float current = 0.f;
            float target = 0.f;
            float content_height = 0.f;
        };

        std::map<int, ScrollData> s_scroll_data;
        ImVec2 s_override_size = ImVec2(-1.f, -1.f);
        GroupState s_state;
    }

    static int HashStable(const std::string& s) {
        uint32_t hash = 2166136261u;
        for (unsigned char c : s) { hash ^= c; hash *= 16777619u; }
        return static_cast<int>(hash);
    }

    static std::string ExtractDisplayName(const std::string& name) {
        size_t pos = name.find('#');
        return pos != std::string::npos ? name.substr(0, pos) : name;
    }

    static float Lerp(float a, float b, float t) { return a + (b - a) * t; }

    static void DrawFrame(ImDrawList* dl, const ImVec2& pos, const ImVec2& size, int alpha) {
        dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), ImColor(17, 17, 17, alpha));
        dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), ImColor(10, 10, 10, alpha));
        dl->AddRect(
            ImVec2(pos.x + 1.f, pos.y + 1.f),
            ImVec2(pos.x + size.x - 1.f, pos.y + size.y - 1.f),
            ImColor(48, 48, 48, alpha)
        );
    }

    static void DrawTitle(ImDrawList* dl, const GroupState& st, int alpha) {
        if (st.name.empty()) return;

        float font_size = ImGui::GetFontSize();
        ImVec2 text_pos(st.frame_pos.x + 12.f, st.frame_pos.y - GROUP_TITLE_OFFSET_Y);
        ImVec2 text_size = ImGui::CalcTextSize(st.name.c_str());

        dl->AddRectFilled(
            ImVec2(st.frame_pos.x + 10.f, st.frame_pos.y),
            ImVec2(st.frame_pos.x + 14.f + text_size.x, st.frame_pos.y + 2.f),
            ImColor(17, 17, 17, alpha)
        );

        dl->AddText(ImGui::GetFont(), font_size, ImVec2(text_pos.x + 1.f, text_pos.y + 1.f), ImColor(0, 0, 0, (int)(alpha * 0.6f)), st.name.c_str());
        dl->AddText(ImGui::GetFont(), font_size, text_pos, ImColor(203, 203, 203, alpha), st.name.c_str());
    }

    struct ScrollbarGeometry {
        ImVec2 track_min, track_max, thumb_min, thumb_max;
        float track_height, thumb_height, max_scroll;
    };

    static ScrollbarGeometry CalculateScrollbar(const GroupState& st, float current_scroll) {
        ScrollbarGeometry geo = {};
        const float track_x = st.frame_pos.x + st.frame_size.x - SCROLLBAR_WIDTH - SCROLLBAR_PADDING;
        const float track_y = st.content_pos.y;
        const float track_height = st.content_size.y;

        geo.track_min = ImVec2(track_x, track_y);
        geo.track_max = ImVec2(track_x + SCROLLBAR_WIDTH, track_y + track_height);
        geo.track_height = track_height;
        geo.max_scroll = std::max(0.f, st.content_height - track_height);

        if (geo.max_scroll <= 0.f) {
            geo.thumb_height = track_height;
            geo.thumb_min = geo.track_min;
            geo.thumb_max = geo.track_max;
            return geo;
        }

        float visible_ratio = track_height / st.content_height;
        geo.thumb_height = std::max(SCROLLBAR_THUMB_MIN, track_height * visible_ratio);
        float scroll_range = track_height - geo.thumb_height;
        float scroll_progress = current_scroll / geo.max_scroll;
        float thumb_offset = scroll_range * scroll_progress;

        geo.thumb_min = ImVec2(track_x + 1.f, track_y + thumb_offset);
        geo.thumb_max = ImVec2(track_x + SCROLLBAR_WIDTH - 1.f, track_y + thumb_offset + geo.thumb_height);
        return geo;
    }

    static void HandleScrollInput(GroupState& st, ScrollData& scroll) {
        if (!st.has_scrollbar) return;

        ImGuiIO& io = ImGui::GetIO();
        const ImVec2 mouse = io.MousePos;
        ScrollbarGeometry geo = CalculateScrollbar(st, scroll.current);
        if (geo.max_scroll <= 0.f) return;

        bool thumb_hovered = ImGui::IsMouseHoveringRect(geo.thumb_min, geo.thumb_max);
        bool track_hovered = ImGui::IsMouseHoveringRect(geo.track_min, geo.track_max);

        if (thumb_hovered && ImGui::IsMouseClicked(0)) {
            st.scrollbar_held = true;
            st.grab_offset = mouse.y - geo.thumb_min.y;
        }

        if (st.scrollbar_held) {
            if (!ImGui::IsMouseDown(0)) {
                st.scrollbar_held = false;
            }
            else {
                float new_thumb_y = mouse.y - geo.track_min.y - st.grab_offset;
                float scroll_range = geo.track_height - geo.thumb_height;
                if (scroll_range > 0.f) {
                    float scroll_ratio = std::clamp(new_thumb_y / scroll_range, 0.f, 1.f);
                    scroll.target = scroll_ratio * geo.max_scroll;
                    scroll.current = scroll.target;
                }
            }
        }

        if (track_hovered && !thumb_hovered && ImGui::IsMouseClicked(0)) {
            float click_y = mouse.y - geo.track_min.y;
            float thumb_center = geo.thumb_height * 0.5f;
            float scroll_range = geo.track_height - geo.thumb_height;
            if (scroll_range > 0.f) {
                float scroll_ratio = std::clamp((click_y - thumb_center) / scroll_range, 0.f, 1.f);
                scroll.target = scroll_ratio * geo.max_scroll;
            }
        }

        ImVec2 content_min = st.frame_pos;
        ImVec2 content_max(st.frame_pos.x + st.frame_size.x, st.frame_pos.y + st.frame_size.y);
        bool content_hovered = ImGui::IsMouseHoveringRect(content_min, content_max);

        if (content_hovered && io.MouseWheel != 0.f) {
            scroll.target -= io.MouseWheel * SCROLL_WHEEL_SPEED;
            scroll.target = std::clamp(scroll.target, 0.f, geo.max_scroll);
        }

        if (std::abs(scroll.current - scroll.target) > 0.5f)
            scroll.current = Lerp(scroll.current, scroll.target, SCROLL_SMOOTH_FACTOR);
        else
            scroll.current = scroll.target;

        scroll.current = std::clamp(scroll.current, 0.f, geo.max_scroll);
    }

    static void DrawScrollbar(ImDrawList* dl, const GroupState& st, float current_scroll, int alpha) {
        if (!st.has_scrollbar) return;
        ScrollbarGeometry geo = CalculateScrollbar(st, current_scroll);
        if (geo.max_scroll <= 0.f) return;

        dl->AddRectFilled(geo.track_min, geo.track_max, ImColor(30, 30, 30, alpha), 2.f);

        bool hovered = ImGui::IsMouseHoveringRect(geo.thumb_min, geo.thumb_max) || st.scrollbar_held;
        ImU32 thumb_color = hovered ? ImColor(90, 90, 90, alpha) : ImColor(65, 65, 65, alpha);
        dl->AddRectFilled(geo.thumb_min, geo.thumb_max, thumb_color, 2.f);

        const float arrow_size = 4.f;

        if (current_scroll < geo.max_scroll - 1.f) {
            float cx = st.frame_pos.x + st.frame_size.x - SCROLLBAR_WIDTH - SCROLLBAR_PADDING - 8.f;
            float cy = st.frame_pos.y + st.frame_size.y - 8.f;
            ImVec2 fade_min(st.content_pos.x, st.frame_pos.y + st.frame_size.y - 20.f);
            ImVec2 fade_max(geo.track_min.x - 2.f, st.frame_pos.y + st.frame_size.y - GROUP_FRAME_PADDING);
            dl->AddRectFilledMultiColor(fade_min, fade_max,
                ImColor(17, 17, 17, 0), ImColor(17, 17, 17, 0),
                ImColor(17, 17, 17, alpha), ImColor(17, 17, 17, alpha)
            );
            dl->AddTriangleFilled(
                ImVec2(cx - arrow_size, cy - arrow_size * 0.5f),
                ImVec2(cx + arrow_size, cy - arrow_size * 0.5f),
                ImVec2(cx, cy + arrow_size * 0.5f),
                ImColor(160, 160, 160, alpha)
            );
        }

        if (current_scroll > 1.f) {
            float cx = st.frame_pos.x + st.frame_size.x - SCROLLBAR_WIDTH - SCROLLBAR_PADDING - 8.f;
            float cy = st.content_pos.y + 6.f;
            ImVec2 fade_min(st.content_pos.x, st.content_pos.y);
            ImVec2 fade_max(geo.track_min.x - 2.f, st.content_pos.y + 18.f);
            dl->AddRectFilledMultiColor(fade_min, fade_max,
                ImColor(17, 17, 17, alpha), ImColor(17, 17, 17, alpha),
                ImColor(17, 17, 17, 0), ImColor(17, 17, 17, 0)
            );
            dl->AddTriangleFilled(
                ImVec2(cx, cy - arrow_size * 0.5f),
                ImVec2(cx - arrow_size, cy + arrow_size * 0.5f),
                ImVec2(cx + arrow_size, cy + arrow_size * 0.5f),
                ImColor(160, 160, 160, alpha)
            );
        }
    }

    void c_group::BeginGroup(const std::string& name, const ImVec2& sizePercent) {
        s_state.id = HashStable(name);
        s_state.name = ExtractDisplayName(name);

        if (s_scroll_data.find(s_state.id) == s_scroll_data.end())
            s_scroll_data[s_state.id] = ScrollData{};

        ScrollData& scroll = s_scroll_data[s_state.id];
        ImVec2 cursor = ImGui::GetCursorScreenPos();
        ImVec2 avail = ImGui::GetContentRegionAvail();

        ImVec2 frame_size(
            std::max(1.f, avail.x * (sizePercent.x / 100.f)),
            std::max(1.f, avail.y * (sizePercent.y / 100.f))
        );

        if (s_override_size.x >= 0.f) frame_size.x = s_override_size.x;
        if (s_override_size.y >= 0.f) frame_size.y = s_override_size.y;

        s_state.frame_pos = cursor;
        s_state.frame_size = frame_size;

        float content_area_height = frame_size.y - GROUP_CONTENT_INSET_Y - GROUP_BOTTOM_PADDING - GROUP_FRAME_PADDING * 2.f;
        s_state.has_scrollbar = scroll.content_height > content_area_height;

        float scrollbar_space = s_state.has_scrollbar ? (SCROLLBAR_WIDTH + SCROLLBAR_PADDING * 2.f) : 0.f;

        s_state.content_pos = ImVec2(
            cursor.x + GROUP_CONTENT_INSET_X + GROUP_FRAME_PADDING,
            cursor.y + GROUP_CONTENT_INSET_Y + GROUP_FRAME_PADDING
        );

        s_state.content_size = ImVec2(
            frame_size.x - GROUP_CONTENT_INSET_X - GROUP_FRAME_PADDING * 2.f - scrollbar_space - 4.f,
            content_area_height
        );

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawFrame(dl, s_state.frame_pos, s_state.frame_size, 255);

        ImGui::SetCursorScreenPos(s_state.content_pos);

        ImGuiWindowFlags flags =
            ImGuiWindowFlags_NoDecoration |
            ImGuiWindowFlags_NoBackground |
            ImGuiWindowFlags_NoSavedSettings |
            ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse;

        std::string child_id = "##grp_" + std::to_string(s_state.id);
        ImGui::BeginChild(child_id.c_str(), s_state.content_size, false, flags);
        ImGui::SetScrollY(scroll.current);
    }

    void c_group::EndGroup() {
        float content_height = ImGui::GetCursorPosY();
        ScrollData& scroll = s_scroll_data[s_state.id];
        scroll.content_height = content_height;
        s_state.content_height = content_height;

        ImGui::EndChild();

        float max_scroll = std::max(0.f, content_height - s_state.content_size.y);
        scroll.target = std::clamp(scroll.target, 0.f, max_scroll);
        scroll.current = std::clamp(scroll.current, 0.f, max_scroll);

        HandleScrollInput(s_state, scroll);

        ImDrawList* dl = ImGui::GetWindowDrawList();
        DrawTitle(dl, s_state, 255);
        DrawScrollbar(dl, s_state, scroll.current, 255);

        s_override_size = ImVec2(-1.f, -1.f);
    }

    void c_group::SetNextSize(const ImVec2& size) { s_override_size = size; }
    void c_group::PopLastSize() { s_override_size = ImVec2(-1.f, -1.f); }
}
