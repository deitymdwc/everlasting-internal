#include "CAndromedaMenu.hpp"

#include <ImGui/imgui.h>

#include <AndromedaClient/CAndromedaClient.hpp>
#include <AndromedaClient/Settings/Settings.hpp>
#include <AndromedaClient/CAndromedaGUI.hpp>
#include <AndromedaClient/Features/CPictureOverlay.hpp>

static CAndromedaMenu g_CAndromedaMenu{};

static constexpr float FADE_SPEED = 5.0f;
static constexpr float WIN_W = 469.f;
static constexpr float WIN_H = 281.f;
static constexpr float HEADER_H = 30.f;

auto CAndromedaMenu::OnRenderMenu() -> void
{
	const bool bCurrentlyVisible = GetAndromedaGUI()->IsVisible();

	if ( bCurrentlyVisible && !m_bWasVisible )
		m_fAlpha = 0.f;

	m_bWasVisible = bCurrentlyVisible;

	if ( !bCurrentlyVisible && m_fAlpha <= 0.f )
		return;

	const float DeltaTime = ImGui::GetIO().DeltaTime;

	if ( bCurrentlyVisible )
		m_fAlpha += DeltaTime * FADE_SPEED;
	else
		m_fAlpha -= DeltaTime * FADE_SPEED;

	if ( m_fAlpha < 0.f ) m_fAlpha = 0.f;
	if ( m_fAlpha > 1.f ) m_fAlpha = 1.f;

	if ( m_fAlpha <= 0.f )
		return;

	ImGui::PushStyleVar( ImGuiStyleVar_Alpha , m_fAlpha );

	auto pBackgroundDrawList = ImGui::GetBackgroundDrawList();
	if ( pBackgroundDrawList )
	{
		const ImGuiViewport* pViewport = ImGui::GetMainViewport();
		ImVec2 vMin = pViewport->Pos;
		ImVec2 vMax( pViewport->Pos.x + pViewport->Size.x , pViewport->Pos.y + pViewport->Size.y );

		const ImU32 dimColor = IM_COL32( 0 , 0 , 0 , static_cast<int>( 120.f * m_fAlpha ) );
		pBackgroundDrawList->AddRectFilled( vMin , vMax , dimColor );
	}

	ImGui::SetNextWindowSize( ImVec2( WIN_W , WIN_H ) , ImGuiCond_Once );

	if ( ImGui::Begin( XorStr( CHEAT_NAME ) , 0 ,
		ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoTitleBar ) )
	{
		ImVec2 windowPos = ImGui::GetWindowPos();
		ImVec2 windowSize = ImGui::GetWindowSize();

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(
			windowPos ,
			ImVec2( windowPos.x + windowSize.x , windowPos.y + HEADER_H ) ,
			IM_COL32( 25 , 25 , 25 , 255 ) ,
			10.f , ImDrawFlags_RoundCornersTop
		);

		ImGui::PushFont( ImGui::GetIO().Fonts->Fonts[ 0 ] );
		ImGui::SetCursorPos( ImVec2( 16.f , ( HEADER_H - ImGui::GetTextLineHeight() ) * 0.5f ) );
		ImGui::TextColored( ImVec4( 0.6f , 0.925f , 0.33f , 1.f ) , "everlasting.hook" );
		ImGui::PopFont();

		static const char* TabNames[] = { "Combat" , "Visual" , "Misc" };
		float tabW = 70.f;
		float tabH = 22.f;
		float tabSpacing = 6.f;
		float tabCount = 3.f;
		float tabsWidth = tabW * tabCount + tabSpacing * ( tabCount - 1.f );
		float tabsStartX = windowSize.x - tabsWidth - 12.f;
		float tabsY = ( HEADER_H - tabH ) * 0.5f;

		for ( int i = 0; i < 3; i++ )
		{
			float tabX = tabsStartX + i * ( tabW + tabSpacing );
			ImVec2 tabMin( windowPos.x + tabX , windowPos.y + tabsY );
			ImVec2 tabMax( windowPos.x + tabX + tabW , windowPos.y + tabsY + tabH );

			bool isActive = ( m_ActiveTab == i );
			ImU32 bgColor = isActive ? IM_COL32( 35 , 35 , 35 , 255 ) : IM_COL32( 20 , 20 , 20 , 255 );

			drawList->AddRectFilled( tabMin , tabMax , bgColor , 6.f );

			ImVec2 textSize = ImGui::CalcTextSize( TabNames[ i ] );
			ImVec2 textPos(
				tabMin.x + ( tabW - textSize.x ) * 0.5f ,
				tabMin.y + ( tabH - textSize.y ) * 0.5f
			);
			ImU32 textColor = isActive ? IM_COL32( 153 , 236 , 85 , 255 ) : IM_COL32( 208 , 208 , 208 , 255 );
			drawList->AddText( textPos , textColor , TabNames[ i ] );

			ImGui::SetCursorPos( ImVec2( tabX , tabsY ) );
			ImGui::InvisibleButton( TabNames[ i ] , ImVec2( tabW , tabH ) );
			if ( ImGui::IsItemClicked() )
				m_ActiveTab = i;
		}

		ImGui::SetCursorPosY( HEADER_H + 8.f );

		ImGui::PushFont( ImGui::GetIO().Fonts->Fonts[ 1 ] );
		RenderContent();
		ImGui::PopFont();
	}

	ImGui::End();

	ImGui::PopStyleVar();
}

auto CAndromedaMenu::RenderContent() -> void
{
	switch ( m_ActiveTab )
	{
		case MENU_TAB_COMBAT:
		{
			RenderCombatTab();
			break;
		}
		case MENU_TAB_VISUAL:
		{
			RenderVisualTab();
			break;
		}
		case MENU_TAB_MISC:
		{
			RenderMiscTab();
			break;
		}
		default:
		{
			break;
		}
	}
}

auto CAndromedaMenu::RenderCombatTab() -> void
{
	if ( RenderSliderFloat( XorStr( "Camera Distance" ) , XorStr( "##Camera.Distance" ) , Settings::Camera::Distance , 1200.f , 3000.f ) )
		GetAndromedaClient()->SetCameraDistance( Settings::Camera::Distance );
}

	auto CAndromedaMenu::RenderVisualTab() -> void
	{
		RenderCheckBox( XorStr( "Illusion Detection" ) , XorStr( "##Visual.IllusionDetection" ) , Settings::Visual::IllusionDetection );
		RenderCheckBox( XorStr( "Last Hit Indicator" ) , XorStr( "##Visual.LastHitIndicator" ) , Settings::Visual::LastHitIndicator );
		RenderCheckBox( XorStr( "HP/Mana Indicator" ) , XorStr( "##Visual.HPManaIndicator" ) , Settings::Visual::HPManaIndicator );
		RenderCheckBox( XorStr( "Visible By Enemy" ) , XorStr( "##Visual.VisibleByEnemy" ) , Settings::Visual::VisibleByEnemy );
	}

auto CAndromedaMenu::RenderMiscTab() -> void
{
	static const char* PictureItems[] = { "None" , "Serega Pirat" , "Kiwi" , "Brood" , "Respect" , "Potuzhno" };
	RenderComboBox( XorStr( "Picture" ) , XorStr( "##Misc.Picture" ) , Settings::Misc::Picture , PictureItems , 6 );
}

auto CAndromedaMenu::RenderCheckBox( const char* szTitle , const char* szStrID , bool& SettingsItem ) -> bool
{
	if ( szTitle )
	{
		ImGui::AlignTextToFramePadding();
		ImGui::Text( szTitle );
		ImGui::SameLine( ImGui::CalcTextSize( szTitle ).x + 16.f );
	}

	const auto LeftPadding = ImGui::GetStyle().FramePadding.x;

	ImGui::Dummy( ImVec2( ImGui::GetContentRegionAvail().x - 27.f - LeftPadding , 0.f ) );
	ImGui::SameLine();

	const auto Ret = ImGui::Checkbox( szStrID , &SettingsItem );

	return Ret;
}

auto CAndromedaMenu::RenderComboBox( const char* szTitle , const char* szStrID , int& v , const char* Items[] , int ItemsCount ) -> bool
{
	if ( szTitle )
	{
		ImGui::AlignTextToFramePadding();
		ImGui::Text( szTitle );
	}

	ImGui::SameLine();

	ImGui::PushItemWidth( -1.f );
	const auto Ret = ImGui::Combo( szStrID , &v , Items , ItemsCount );
	ImGui::PopItemWidth();

	return Ret;
}

auto CAndromedaMenu::RenderSliderInt( const char* szTitle , const char* szStrID , int& Value , int Min , int Max ) -> bool
{
	if ( szTitle )
	{
		ImGui::AlignTextToFramePadding();
		ImGui::Text( szTitle );
	}

	ImGui::SameLine();

	ImGui::PushItemWidth( -1.f );
	const auto Ret = ImGui::SliderInt( szStrID , &Value , Min , Max );
	ImGui::PopItemWidth();

	return Ret;
}

auto CAndromedaMenu::RenderSliderFloat( const char* szTitle , const char* szStrID , float& v , float min , float max ) -> bool
{
	if ( szTitle )
	{
		ImGui::AlignTextToFramePadding();
		ImGui::Text( szTitle );
		ImGui::SameLine( ImGui::CalcTextSize( szTitle ).x + 16.f );
	}

	ImGui::PushItemWidth( -1.f );
	const auto Ret = ImGui::SliderFloat( szStrID , &v , min , max , "%.3f" , ImGuiSliderFlags_AlwaysClamp );
	ImGui::PopItemWidth();

	return Ret;
}

auto GetAndromedaMenu() -> CAndromedaMenu*
{
	return &g_CAndromedaMenu;
}
