#pragma once

#include <Common/Common.hpp>

class CAndromedaMenu final
{
public:
	auto OnRenderMenu() -> void;

private:
	enum EMenuTab_t : int
	{
		MENU_TAB_COMBAT ,
		MENU_TAB_VISUAL ,
		MENU_TAB_MISC ,
		MENU_TAB_MAX
	};

private:
	auto RenderContent() -> void;

	auto RenderCombatTab() -> void;
	auto RenderVisualTab() -> void;
	auto RenderMiscTab() -> void;

	auto RenderCheckBox( const char* szTitle , const char* szStrID , bool& SettingsItem ) -> bool;
	auto RenderComboBox( const char* szTitle , const char* szStrID , int& v , const char* Items[] , int ItemsCount ) -> bool;
	auto RenderSliderInt( const char* szTitle , const char* szStrID , int& Value , int Min , int Max ) -> bool;
	auto RenderSliderFloat( const char* szTitle , const char* szStrID , float& v , float min , float max ) -> bool;

private:
	int m_ActiveTab = MENU_TAB_COMBAT;

public:
	float m_fAlpha = 0.f;
	bool m_bWasVisible = false;
};

auto GetAndromedaMenu() -> CAndromedaMenu*;
