#pragma once

#include <Common/Common.hpp>
#include <ImGui/imgui.h>

class CAndromedaMenu final
{
public:
	auto OnRenderMenu() -> void;

private:
	enum EMenuTab_t : int
	{
		MENU_TAB_COMBAT = 0,
		MENU_TAB_VISUAL,
		MENU_TAB_MISC,
		MENU_TAB_MAX
	};

private:
	auto RenderSidebar( const ImVec2& pos , const ImVec2& size , ImDrawList* drawList ) -> void;
	auto RenderTabContent( const ImVec2& pos , const ImVec2& size ) -> void;

	auto RenderCombatTab() -> void;
	auto RenderVisualTab() -> void;
	auto RenderMiscTab() -> void;

	// Modern Custom Widgets
	auto RenderSectionHeader( const char* title ) -> void;
	auto RenderToggle( const char* label , bool* value ) -> bool;
	auto RenderSliderFloat( const char* label , float* value , float min , float max , const char* format = "%.0f" ) -> bool;
	auto RenderCombo( const char* label , int* current_item , const char* const items[] , int items_count , bool disabled = false , const char* custom_preview = nullptr ) -> bool;

	auto CheckSecretInput() -> void;

private:
	int m_ActiveTab = MENU_TAB_COMBAT;
	int m_PreviousTab = MENU_TAB_COMBAT;

	float m_fTabSwitchAnim = 1.f;
	float m_fSidebarTabY = 0.f;
	bool  m_bWasVisible = false;

	bool m_bThemeUnlocked = false;
	int  m_nSavedCustomPicture = 0;
	int  m_nSecretProgress = 0;

public:
	float m_fMenuAlpha = 0.f;
};

auto GetAndromedaMenu() -> CAndromedaMenu*;
