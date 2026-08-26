#pragma once
#include "form.h"
#include "checkbox.h"
#include "slider.h"
#include "dropdown.h"
#include "tab.h"
#include <string>

namespace MenuSystem {
    struct CombatTab : Tab {
        void init() override {
            SetTitle("Combat");
            SetIcon("C");
            SetColumnCount(1);
            SetColumnTitle(0, "Combat");
        }
    };

    struct VisualTab : Tab {
        c_checkbox* illusion_detection;
        c_checkbox* last_hit_indicator;
        c_checkbox* hp_mana_indicator;
        c_checkbox* visible_by_enemy;

        VisualTab() {
            illusion_detection = new c_checkbox();
            last_hit_indicator = new c_checkbox();
            hp_mana_indicator = new c_checkbox();
            visible_by_enemy = new c_checkbox();
        }

        void init() override {
            SetTitle("Visual");
            SetIcon("V");
            SetColumnCount(1);
            SetColumnTitle(0, "Visual");

            illusion_detection->setup("Illusion Detection", "illusions");
            RegisterElement(illusion_detection);

            last_hit_indicator->setup("Last Hit Indicator", "lasthit");
            RegisterElement(last_hit_indicator);

            hp_mana_indicator->setup("HP/Mana Indicator", "hpmana");
            RegisterElement(hp_mana_indicator);

            visible_by_enemy->setup("Visible By Enemy", "visible");
            RegisterElement(visible_by_enemy);
        }
    };

    struct MiscTab : Tab {
        c_slider* camera_distance;

        MiscTab() {
            camera_distance = new c_slider();
        }

        void init() override {
            SetTitle("Misc");
            SetIcon("M");
            SetColumnCount(1);
            SetColumnTitle(0, "Misc");

            camera_distance->setup("Camera Distance", "camdist", 1200.f, 3000.f, true, 0, 1500.f, 10.f, "");
            RegisterElement(camera_distance);
        }
    };

    struct MenuManager {
        c_form main;
        VisualTab* visuals = nullptr;
        MiscTab* misc = nullptr;

        void Initialize() {
            main.m_open = true;

            ImGuiIO& io = ImGui::GetIO();
            io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
            io.MouseDrawCursor = false;

            auto* combat = new CombatTab();
            combat->init();
            main.RegisterTab(combat);

            visuals = new VisualTab();
            visuals->init();
            main.RegisterTab(visuals);

            misc = new MiscTab();
            misc->init();
            main.RegisterTab(misc);
        }

        void Render() { main.Render(); }
        bool IsOpen() const { return main.IsOpen(); }
        bool Toggle() { main.Toggle(); return main.IsOpen(); }
    };
}

extern MenuSystem::MenuManager g_MenuManager;
