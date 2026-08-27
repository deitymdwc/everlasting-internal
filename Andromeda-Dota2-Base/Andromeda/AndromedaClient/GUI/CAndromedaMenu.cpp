#include "CAndromedaMenu.hpp"

#include <cmath>
#include <cctype>
#include <algorithm>
#include <ImGui/imgui.h>
#include <ImGui/imgui_internal.h>

#include <AndromedaClient/CAndromedaClient.hpp>
#include <AndromedaClient/Settings/Settings.hpp>
#include <AndromedaClient/CAndromedaGUI.hpp>

static CAndromedaMenu g_CAndromedaMenu{};

static constexpr float MENU_WIDTH   = 760.0f;
static constexpr float MENU_HEIGHT  = 490.0f;
static constexpr float SIDEBAR_W    = 185.0f;

// Easing & Lerp Helpers
static inline auto EaseOutExpo( float x ) -> float
{
	return x >= 1.0f ? 1.0f : 1.0f - std::pow( 2.0f , -10.0f * x );
}

static inline auto EaseOutQuad( float x ) -> float
{
	return 1.0f - ( 1.0f - x ) * ( 1.0f - x );
}

static inline auto Lerp( float a , float b , float t ) -> float
{
	return a + ( b - a ) * t;
}

static inline auto LerpColor( const ImVec4& c1 , const ImVec4& c2 , float t ) -> ImVec4
{
	return ImVec4(
		Lerp( c1.x , c2.x , t ) ,
		Lerp( c1.y , c2.y , t ) ,
		Lerp( c1.z , c2.z , t ) ,
		Lerp( c1.w , c2.w , t )
	);
}

// Sleek Tab Icon Drawer
static auto DrawTabIcon( ImDrawList* drawList , int iconIndex , const ImVec2& center , ImU32 color , bool active ) -> void
{
	const float s = active ? 7.0f : 6.0f;

	switch ( iconIndex )
	{
		case 0: // Crosshair / Combat
		{
			drawList->AddCircle( center , s , color , 16 , 1.5f );
			drawList->AddLine( ImVec2( center.x - s - 2.5f , center.y ) , ImVec2( center.x - 2.0f , center.y ) , color , 1.5f );
			drawList->AddLine( ImVec2( center.x + 2.0f , center.y ) , ImVec2( center.x + s + 2.5f , center.y ) , color , 1.5f );
			drawList->AddLine( ImVec2( center.x , center.y - s - 2.5f ) , ImVec2( center.x , center.y - 2.0f ) , color , 1.5f );
			drawList->AddLine( ImVec2( center.x , center.y + 2.0f ) , ImVec2( center.x , center.y + s + 2.5f ) , color , 1.5f );
			break;
		}
		case 1: // Eye / Visuals
		{
			drawList->AddCircleFilled( center , 2.5f , color , 12 );
			drawList->AddEllipse( center , ImVec2( s + 2.0f , s - 2.0f ) , color , 0.f , 16 , 1.5f );
			break;
		}
		default: // Sliders / Misc
		{
			drawList->AddRectFilled( ImVec2( center.x - s , center.y - s ) , ImVec2( center.x + s , center.y + s ) , color , 2.5f );
			drawList->AddLine( ImVec2( center.x - 3.5f , center.y ) , ImVec2( center.x + 3.5f , center.y ) , color , 1.5f );
			drawList->AddLine( ImVec2( center.x , center.y - 3.5f ) , ImVec2( center.x , center.y + 3.5f ) , color , 1.5f );
			break;
		}
	}
}

// Secret Typing Listener for unlocking Astolfo Theme ("astolfo")
auto CAndromedaMenu::CheckSecretInput() -> void
{
	if ( Settings::Misc::Theme != 1 || m_bThemeUnlocked )
		return;

	ImGuiIO& io = ImGui::GetIO();
	static const char secret[] = "astolfo";

	for ( int n = 0; n < io.InputQueueCharacters.Size; n++ )
	{
		ImWchar c = io.InputQueueCharacters[ n ];
		if ( c <= 0 || c > 255 )
			continue;

		char ch = static_cast<char>( std::tolower( static_cast<unsigned char>( c ) ) );

		if ( ch == secret[ m_nSecretProgress ] )
		{
			m_nSecretProgress++;
			if ( secret[ m_nSecretProgress ] == '\0' )
			{
				m_bThemeUnlocked = true;
				m_nSecretProgress = 0;
			}
		}
		else if ( ch == secret[ 0 ] )
		{
			m_nSecretProgress = 1;
		}
		else
		{
			m_nSecretProgress = 0;
		}
	}
}

auto CAndromedaMenu::OnRenderMenu() -> void
{
	const bool bVisible = GetAndromedaGUI()->IsVisible();
	const float dt = ImGui::GetIO().DeltaTime;

	// State machine for Theme switching and saved Custom Picture
	static int s_nPrevTheme = -1;
	if ( s_nPrevTheme != Settings::Misc::Theme )
	{
		if ( Settings::Misc::Theme == 1 ) // Switched to Astolfo
		{
			m_bThemeUnlocked = false;
			m_nSecretProgress = 0;
			if ( s_nPrevTheme == 0 )
			{
				m_nSavedCustomPicture = Settings::Misc::Picture;
			}
		}
		else if ( Settings::Misc::Theme == 0 ) // Switched back to Custom / Default
		{
			m_bThemeUnlocked = false;
			m_nSecretProgress = 0;
			Settings::Misc::Picture = m_nSavedCustomPicture;
		}
		s_nPrevTheme = Settings::Misc::Theme;
	}

	if ( bVisible && !m_bWasVisible )
	{
		m_fMenuAlpha = 0.0f;
		m_fTabSwitchAnim = 1.0f;
	}
	m_bWasVisible = bVisible;

	if ( bVisible )
		m_fMenuAlpha = ( m_fMenuAlpha + dt * 5.5f < 1.0f ) ? m_fMenuAlpha + dt * 5.5f : 1.0f;
	else
		m_fMenuAlpha = ( m_fMenuAlpha - dt * 6.5f > 0.0f ) ? m_fMenuAlpha - dt * 6.5f : 0.0f;

	if ( m_fMenuAlpha <= 0.001f )
		return;

	// Check secret typing input while menu is open
	if ( bVisible )
	{
		CheckSecretInput();
	}

	const float easedAlpha = EaseOutQuad( m_fMenuAlpha );
	const float scaleAnim = 0.94f + 0.06f * EaseOutExpo( m_fMenuAlpha );
	const float slideAnim = ( 1.0f - EaseOutExpo( m_fMenuAlpha ) ) * 22.0f;

	const ImGuiViewport* pViewport = ImGui::GetMainViewport();
	const ImVec2 viewportCenter = pViewport->GetCenter();
	const ImVec2 windowSize( MENU_WIDTH * scaleAnim , MENU_HEIGHT * scaleAnim );
	const ImVec2 windowPos( viewportCenter.x - windowSize.x * 0.5f , viewportCenter.y - windowSize.y * 0.5f + slideAnim );

	// Background Dimmer
	ImDrawList* bgDrawList = ImGui::GetBackgroundDrawList();
	if ( bgDrawList )
	{
		bgDrawList->AddRectFilled(
			pViewport->Pos ,
			ImVec2( pViewport->Pos.x + pViewport->Size.x , pViewport->Pos.y + pViewport->Size.y ) ,
			IM_COL32( 4 , 6 , 12 , static_cast<int>( 150.0f * easedAlpha ) )
		);
	}

	ImGui::PushStyleVar( ImGuiStyleVar_Alpha , easedAlpha );
	ImGui::SetNextWindowPos( windowPos , ImGuiCond_Always );
	ImGui::SetNextWindowSize( windowSize , ImGuiCond_Always );

	constexpr ImGuiWindowFlags winFlags =
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_NoBringToFrontOnFocus |
		ImGuiWindowFlags_NoBackground;

	if ( ImGui::Begin( XorStr( "##EverlastingMenuMain" ) , nullptr , winFlags ) )
	{
		ImDrawList* drawList = ImGui::GetWindowDrawList();
		const ImVec2 winMin = ImGui::GetWindowPos();
		const ImVec2 winMax( winMin.x + ImGui::GetWindowSize().x , winMin.y + ImGui::GetWindowSize().y );

		const bool isAstolfo = ( Settings::Misc::Theme == 1 );
		const float time = static_cast<float>( ImGui::GetTime() );

		// Palette definitions
		const ImVec4 accentCol    = isAstolfo ? ImVec4( 1.00f , 0.28f , 0.62f , 1.0f ) : ImVec4( 0.22f , 0.85f , 0.48f , 1.0f );
		const ImVec4 accentBright = isAstolfo ? ImVec4( 1.00f , 0.85f , 0.95f , 1.0f ) : ImVec4( 0.70f , 1.00f , 0.80f , 1.0f );
		const ImVec4 bodyBg       = isAstolfo ? ImVec4( 0.085f , 0.035f , 0.075f , 0.98f ) : ImVec4( 0.070f , 0.080f , 0.110f , 0.98f );
		const ImVec4 sidebarBg    = isAstolfo ? ImVec4( 0.120f , 0.045f , 0.105f , 0.98f ) : ImVec4( 0.090f , 0.102f , 0.140f , 0.98f );

		// Outer Drop Shadow
		for ( int i = 1; i <= 6; i++ )
		{
			const float o = static_cast<float>( i * 2 );
			const int shadowAlpha = static_cast<int>( ( 20.0f / static_cast<float>( i ) ) * easedAlpha );
			drawList->AddRectFilled(
				ImVec2( winMin.x - o , winMin.y - o ) ,
				ImVec2( winMax.x + o , winMax.y + o ) ,
				IM_COL32( 0 , 0 , 0 , shadowAlpha ) ,
				14.0f + o
			);
		}

		// Body & Sidebar Background
		drawList->AddRectFilled( winMin , winMax , ImGui::ColorConvertFloat4ToU32( bodyBg ) , 14.0f );
		drawList->AddRectFilled( winMin , ImVec2( winMin.x + SIDEBAR_W , winMax.y ) , ImGui::ColorConvertFloat4ToU32( sidebarBg ) , 14.0f , ImDrawFlags_RoundCornersLeft );

		// Astolfo Ambient Aurora Bloom & Top Edge Glow
		if ( isAstolfo )
		{
			drawList->PushClipRect( winMin , winMax , true );

			const float wave1 = ( std::sin( time * 0.8f ) + 1.0f ) * 0.5f;
			const float wave2 = ( std::cos( time * 1.2f ) + 1.0f ) * 0.5f;

			// Top-Right Sakura Ambient Bloom
			const ImVec2 bloomCenter( winMax.x - 60.0f , winMin.y + 70.0f );
			const ImU32 bloomColor = IM_COL32( 255 , 55 , 150 , static_cast<int>( 14.0f + wave1 * 12.0f ) );
			drawList->AddCircleFilled( bloomCenter , 130.0f , bloomColor , 24 );

			// Bottom-Left Lavender Bloom
			const ImVec2 bloom2Center( winMin.x + SIDEBAR_W + 50.0f , winMax.y - 60.0f );
			const ImU32 bloom2Color = IM_COL32( 180 , 70 , 220 , static_cast<int>( 10.0f + wave2 * 10.0f ) );
			drawList->AddCircleFilled( bloom2Center , 110.0f , bloom2Color , 24 );

			// Sleek Top-Edge Glowing Ribbon
			const ImU32 edgePink = IM_COL32( 255 , 72 , 158 , static_cast<int>( 140.0f + wave1 * 60.0f ) );
			const ImU32 edgeWhite = IM_COL32( 255 , 220 , 242 , static_cast<int>( 180.0f + wave2 * 75.0f ) );
			drawList->AddRectFilledMultiColor(
				ImVec2( winMin.x + 14.0f , winMin.y ) ,
				ImVec2( winMax.x - 14.0f , winMin.y + 2.0f ) ,
				edgePink , edgeWhite , edgeWhite , edgePink
			);

			drawList->PopClipRect();
		}

		// Outer Border
		const ImU32 borderCol = ImGui::ColorConvertFloat4ToU32( ImVec4( accentCol.x , accentCol.y , accentCol.z , 0.32f ) );
		drawList->AddRect( winMin , winMax , borderCol , 14.0f , 0 , 1.0f );

		// Vertical Divider Line
		drawList->AddLine(
			ImVec2( winMin.x + SIDEBAR_W , winMin.y + 14.0f ) ,
			ImVec2( winMin.x + SIDEBAR_W , winMax.y - 14.0f ) ,
			IM_COL32( 255 , 255 , 255 , 14 ) ,
			1.0f
		);

		// Render Sidebar Navigation
		RenderSidebar( winMin , ImVec2( SIDEBAR_W , winMax.y - winMin.y ) , drawList );

		// Render Main Content Area
		const ImVec2 contentPos( winMin.x + SIDEBAR_W + 28.0f , winMin.y + 24.0f );
		const ImVec2 contentSize( winMax.x - contentPos.x - 28.0f , winMax.y - contentPos.y - 24.0f );

		RenderTabContent( contentPos , contentSize );
	}
	ImGui::End();

	ImGui::PopStyleVar();
}

auto CAndromedaMenu::RenderSidebar( const ImVec2& pos , const ImVec2& size , ImDrawList* drawList ) -> void
{
	const bool isAstolfo = ( Settings::Misc::Theme == 1 );
	const ImVec4 accentCol    = isAstolfo ? ImVec4( 1.00f , 0.28f , 0.62f , 1.0f ) : ImVec4( 0.22f , 0.85f , 0.48f , 1.0f );
	const ImVec4 accentBright = isAstolfo ? ImVec4( 1.00f , 0.85f , 0.95f , 1.0f ) : ImVec4( 0.70f , 1.00f , 0.80f , 1.0f );

	ImFont** fonts = ImGui::GetIO().Fonts->Fonts.Data;

	// Branding: Title + Subtitle
	const ImVec2 titlePos( pos.x + 18.0f , pos.y + 24.0f );
	const char* szBrandTitle = isAstolfo ? "everlasting.hook <3" : "everlasting.hook";
	const char* szBrandSub   = isAstolfo ? "internal nya~ :3" : "internal";

	drawList->AddText( fonts[ 0 ] , 15.5f , titlePos , ImGui::ColorConvertFloat4ToU32( accentBright ) , szBrandTitle );

	const ImVec2 subPos( pos.x + 18.0f , pos.y + 44.0f );
	drawList->AddText( fonts[ 1 ] , 12.0f , subPos , IM_COL32( 255 , 255 , 255 , 90 ) , szBrandSub );

	// Tab labels & subtitles (Astolfo Cute Nya Language vs Default)
	static const char* DefaultTabLabels[] = { "Combat" , "Visuals" , "Settings" };
	static const char* DefaultTabSubs[]   = { "Aim & Distance" , "Overlay ESP" , "Theme & Config" };

	static const char* AstolfoTabLabels[] = { "Combat Nya~ <3" , "Visuals <3" , "Settings :3" };
	static const char* AstolfoTabSubs[]   = { "Camera Zoomies :3" , "ESP & Sniffers Nya~" , "Cute Styles & Themes~" };

	const char** TabLabels = isAstolfo ? AstolfoTabLabels : DefaultTabLabels;
	const char** TabSubs   = isAstolfo ? AstolfoTabSubs : DefaultTabSubs;

	const float tabStartY = pos.y + 88.0f;
	const float tabHeight = 46.0f;
	const float tabSpacing = 6.0f;

	// Smooth animated indicator position lerping
	const float targetY = tabStartY + static_cast<float>( m_ActiveTab ) * ( tabHeight + tabSpacing );
	if ( m_fSidebarTabY <= 0.0f )
		m_fSidebarTabY = targetY;
	else
		m_fSidebarTabY = Lerp( m_fSidebarTabY , targetY , ImGui::GetIO().DeltaTime * 14.0f );

	// Active tab indicator pill
	const ImVec2 activePillMin( pos.x + 10.0f , m_fSidebarTabY );
	const ImVec2 activePillMax( pos.x + size.x - 10.0f , m_fSidebarTabY + tabHeight );
	const ImU32 pillBgCol = ImGui::ColorConvertFloat4ToU32( ImVec4( accentCol.x , accentCol.y , accentCol.z , 0.16f ) );
	const ImU32 indicatorCol = ImGui::ColorConvertFloat4ToU32( accentCol );

	drawList->AddRectFilled( activePillMin , activePillMax , pillBgCol , 7.0f );
	drawList->AddRectFilled( ImVec2( activePillMin.x , activePillMin.y + 8.0f ) , ImVec2( activePillMin.x + 3.0f , activePillMax.y - 8.0f ) , indicatorCol , 2.0f );

	for ( int i = 0; i < MENU_TAB_MAX; i++ )
	{
		const float currentTabY = tabStartY + static_cast<float>( i ) * ( tabHeight + tabSpacing );
		const ImVec2 tabMin( pos.x + 10.0f , currentTabY );
		const ImVec2 tabMax( pos.x + size.x - 10.0f , currentTabY + tabHeight );

		const bool isHovered = ImGui::IsMouseHoveringRect( tabMin , tabMax );
		const bool isActive = ( m_ActiveTab == i );

		if ( isHovered && !isActive )
			drawList->AddRectFilled( tabMin , tabMax , IM_COL32( 255 , 255 , 255 , 8 ) , 7.0f );

		// Tab Icon
		const ImU32 iconColor = isActive ? ImGui::ColorConvertFloat4ToU32( accentBright ) : ( isHovered ? IM_COL32( 255 , 255 , 255 , 190 ) : IM_COL32( 255 , 255 , 255 , 100 ) );
		DrawTabIcon( drawList , i , ImVec2( tabMin.x + 20.0f , tabMin.y + tabHeight * 0.5f ) , iconColor , isActive );

		// Tab Title & Subtitle
		const ImVec4 titleColor = isActive ? accentBright : ( isHovered ? ImVec4( 1.0f , 1.0f , 1.0f , 0.90f ) : ImVec4( 1.0f , 1.0f , 1.0f , 0.55f ) );
		drawList->AddText( fonts[ 0 ] , 14.5f , ImVec2( tabMin.x + 38.0f , tabMin.y + 7.0f ) , ImGui::ColorConvertFloat4ToU32( titleColor ) , TabLabels[ i ] );
		drawList->AddText( fonts[ 1 ] , 11.5f , ImVec2( tabMin.x + 38.0f , tabMin.y + 24.0f ) , IM_COL32( 255 , 255 , 255 , isActive ? 110 : 65 ) , TabSubs[ i ] );

		// Interactive button
		ImGui::SetCursorScreenPos( tabMin );
		char btnId[ 32 ];
		sprintf_s( btnId , "##TabBtn_%d" , i );
		if ( ImGui::InvisibleButton( btnId , ImVec2( tabMax.x - tabMin.x , tabHeight ) ) )
		{
			if ( m_ActiveTab != i )
			{
				m_PreviousTab = m_ActiveTab;
				m_ActiveTab = i;
				m_fTabSwitchAnim = 0.0f;
			}
		}
	}
}

auto CAndromedaMenu::RenderTabContent( const ImVec2& pos , const ImVec2& size ) -> void
{
	const bool isAstolfo = ( Settings::Misc::Theme == 1 );

	static const char* DefaultTabHeaders[] = { "Combat Settings" , "Visual ESP" , "Configuration & Themes" };
	static const char* DefaultTabDescriptions[] = { "Configure in-game combat and camera view distance" , "Manage player esp, status indicators and detection overlays" , "Select visual themes and personalized profile settings" };

	static const char* AstolfoTabHeaders[] = { "Combat Settings Nya~ <3" , "Visual ESP <3" , "Cute Themes & Settings :3" };
	static const char* AstolfoTabDescriptions[] = { "Adjust camera zoomies and combat helpers~ :3" , "Track heroes, sniff illusions and true sight exposure Nya~" , "Customize femboy styles and waifu pictures Nya~ <3" };

	const char** TabHeaders = isAstolfo ? AstolfoTabHeaders : DefaultTabHeaders;
	const char** TabDescriptions = isAstolfo ? AstolfoTabDescriptions : DefaultTabDescriptions;

	ImFont** fonts = ImGui::GetIO().Fonts->Fonts.Data;
	ImDrawList* drawList = ImGui::GetWindowDrawList();

	// Section Title & Description
	drawList->AddText( fonts[ 0 ] , 16.0f , pos , IM_COL32( 250 , 252 , 255 , 245 ) , TabHeaders[ m_ActiveTab ] );
	drawList->AddText( fonts[ 1 ] , 12.0f , ImVec2( pos.x , pos.y + 22.0f ) , IM_COL32( 255 , 255 , 255 , 95 ) , TabDescriptions[ m_ActiveTab ] );

	// Separator line
	drawList->AddLine(
		ImVec2( pos.x , pos.y + 46.0f ) ,
		ImVec2( pos.x + size.x , pos.y + 46.0f ) ,
		IM_COL32( 255 , 255 , 255 , 14 ) ,
		1.0f
	);

	// Smooth Content Slide/Fade Transition
	m_fTabSwitchAnim = ( m_fTabSwitchAnim + ImGui::GetIO().DeltaTime * 6.5f < 1.0f ) ? m_fTabSwitchAnim + ImGui::GetIO().DeltaTime * 6.5f : 1.0f;
	const float contentFade = EaseOutQuad( m_fTabSwitchAnim );
	const float contentSlide = ( 1.0f - EaseOutExpo( m_fTabSwitchAnim ) ) * 14.0f;

	const ImVec2 childPos( pos.x , pos.y + 56.0f + contentSlide );
	const ImVec2 childSize( size.x , size.y - 56.0f );

	ImGui::SetCursorScreenPos( childPos );
	ImGui::PushStyleVar( ImGuiStyleVar_Alpha , contentFade );
	ImGui::PushFont( fonts[ 1 ] );

	if ( ImGui::BeginChild( "##TabContentRegion" , childSize , false , ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar ) )
	{
		switch ( m_ActiveTab )
		{
			case MENU_TAB_COMBAT:
				RenderCombatTab();
				break;
			case MENU_TAB_VISUAL:
				RenderVisualTab();
				break;
			case MENU_TAB_MISC:
				RenderMiscTab();
				break;
		}
	}
	ImGui::EndChild();

	ImGui::PopFont();
	ImGui::PopStyleVar();
}

auto CAndromedaMenu::RenderCombatTab() -> void
{
	const bool isAstolfo = ( Settings::Misc::Theme == 1 );

	RenderSectionHeader( isAstolfo ? "Camera Zoomies <3" : "Camera Adjustments" );

	if ( RenderSliderFloat( isAstolfo ? "Camera Distance Nya~ <3" : "Camera Distance" , &Settings::Camera::Distance , 1200.0f , 3000.0f , "%.0f px" ) )
	{
		GetAndromedaClient()->SetCameraDistance( Settings::Camera::Distance );
	}
}

auto CAndromedaMenu::RenderVisualTab() -> void
{
	const bool isAstolfo = ( Settings::Misc::Theme == 1 );

	RenderSectionHeader( isAstolfo ? "Hero & Entity ESP Nya~ :3" : "Player & Entity ESP" );

	RenderToggle( isAstolfo ? "Illusion Sniffer Nya~ :3" : "Illusion Detection" , &Settings::Visual::IllusionDetection );
	RenderToggle( isAstolfo ? "Last Hit Helper-chan <3" : "Last Hit Indicator" , &Settings::Visual::LastHitIndicator );
	RenderToggle( isAstolfo ? "Health & Mana Tracker :3" : "HP / Mana Overlay" , &Settings::Visual::HPManaIndicator );
	RenderToggle( isAstolfo ? "Spotted by Enemies Nya~!" : "Visible By Enemy Alert" , &Settings::Visual::VisibleByEnemy );
}

auto CAndromedaMenu::RenderMiscTab() -> void
{
	const bool isAstolfo = ( Settings::Misc::Theme == 1 );

	RenderSectionHeader( isAstolfo ? "Cute Theme Customization <3" : "Visual Customization" );

	static const char* PictureItems[] = { "None" , "Serega Pirat" , "Kiwi" , "Brood" , "Respect" , "Potuzhno" };
	static const char* ThemeItems[]   = { "Default" , "Astolfo" };

	// Picture Dropdown: Locked in Astolfo Theme, Active in Custom Theme
	if ( isAstolfo )
	{
		RenderCombo( "Overlay Waifu Picture~ <3" , &Settings::Misc::Picture , PictureItems , 6 , true , "Astolfo-chan <3 (Exclusive)" );
	}
	else
	{
		RenderCombo( "Overlay Picture" , &Settings::Misc::Picture , PictureItems , 6 , false , nullptr );
	}

	// Interface Theme Dropdown: Locked in Astolfo Theme until "astolfo" typed
	if ( isAstolfo )
	{
		const char* szAstolfoPreview = m_bThemeUnlocked ? "Astolfo <3 (Unlocked~)" : "Astolfo <3 (Locked :3)";
		if ( RenderCombo( "UI Style Nya~ <3" , &Settings::Misc::Theme , ThemeItems , 2 , !m_bThemeUnlocked , szAstolfoPreview ) )
		{
			GetAndromedaGUI()->UpdateStyle();
		}
	}
	else
	{
		if ( RenderCombo( "Interface Theme" , &Settings::Misc::Theme , ThemeItems , 2 , false , nullptr ) )
		{
			GetAndromedaGUI()->UpdateStyle();
		}
	}
}

auto CAndromedaMenu::RenderSectionHeader( const char* title ) -> void
{
	const bool isAstolfo = ( Settings::Misc::Theme == 1 );
	const ImVec4 accentCol = isAstolfo ? ImVec4( 1.00f , 0.28f , 0.62f , 1.0f ) : ImVec4( 0.22f , 0.85f , 0.48f , 1.0f );

	ImGui::Spacing();
	ImGui::PushFont( ImGui::GetIO().Fonts->Fonts[ 0 ] );
	ImGui::TextColored( accentCol , "%s" , title );
	ImGui::PopFont();
	ImGui::Spacing();
}

auto CAndromedaMenu::RenderToggle( const char* label , bool* value ) -> bool
{
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	if ( window->SkipItems )
		return false;

	ImGuiContext& g = *GImGui;
	const ImGuiID id = window->GetID( label );
	const ImVec2 pos = window->DC.CursorPos;

	const float width = ImGui::GetContentRegionAvail().x;
	const float height = 38.0f;
	const ImRect total_bb( pos , ImVec2( pos.x + width , pos.y + height ) );

	ImGui::ItemSize( total_bb , 0.0f );
	if ( !ImGui::ItemAdd( total_bb , id ) )
		return false;

	bool hovered , held;
	bool pressed = ImGui::ButtonBehavior( total_bb , id , &hovered , &held );
	if ( pressed )
	{
		*value = !( *value );
		ImGui::MarkItemEdited( id );
	}

	// Persistent animation state
	struct SwitchAnimState { float t; };
	SwitchAnimState* state = ImGui::GetStateStorage()->GetVoidPtr( id ) ? (SwitchAnimState*)ImGui::GetStateStorage()->GetVoidPtr( id ) : nullptr;
	if ( !state )
	{
		state = new SwitchAnimState{ *value ? 1.0f : 0.0f };
		ImGui::GetStateStorage()->SetVoidPtr( id , state );
	}
	state->t = Lerp( state->t , *value ? 1.0f : 0.0f , g.IO.DeltaTime * 14.0f );

	const bool isAstolfo = ( Settings::Misc::Theme == 1 );
	const ImVec4 accentCol = isAstolfo ? ImVec4( 1.00f , 0.28f , 0.62f , 1.0f ) : ImVec4( 0.22f , 0.85f , 0.48f , 1.0f );

	ImDrawList* drawList = window->DrawList;

	// Background card
	const ImU32 cardBg = hovered ? IM_COL32( 255 , 255 , 255 , 12 ) : IM_COL32( 255 , 255 , 255 , 6 );
	drawList->AddRectFilled( total_bb.Min , total_bb.Max , cardBg , 8.0f );

	// Label Text
	const ImVec2 textPos( total_bb.Min.x + 14.0f , total_bb.Min.y + ( height - ImGui::GetTextLineHeight() ) * 0.5f );
	drawList->AddText( textPos , *value ? IM_COL32( 245 , 245 , 250 , 255 ) : IM_COL32( 180 , 185 , 195 , 200 ) , label );

	// Switch Pill
	const float switchW = 38.0f;
	const float switchH = 20.0f;
	const ImVec2 switchMin( total_bb.Max.x - switchW - 14.0f , total_bb.Min.y + ( height - switchH ) * 0.5f );
	const ImVec2 switchMax( switchMin.x + switchW , switchMin.y + switchH );

	const ImVec4 trackColor = LerpColor( ImVec4( 0.17f , 0.19f , 0.25f , 1.0f ) , accentCol , state->t );
	drawList->AddRectFilled( switchMin , switchMax , ImGui::ColorConvertFloat4ToU32( trackColor ) , 10.0f );

	// Switch Knob
	const float knobRadius = 7.0f;
	const float knobX = Lerp( switchMin.x + 3.0f + knobRadius , switchMax.x - 3.0f - knobRadius , state->t );
	const float knobY = switchMin.y + switchH * 0.5f;

	drawList->AddCircleFilled( ImVec2( knobX , knobY ) , knobRadius , IM_COL32( 255 , 255 , 255 , 255 ) );

	return pressed;
}

auto CAndromedaMenu::RenderSliderFloat( const char* label , float* value , float min , float max , const char* format ) -> bool
{
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	if ( window->SkipItems )
		return false;

	ImGuiContext& g = *GImGui;
	const ImGuiID id = window->GetID( label );
	const ImVec2 pos = window->DC.CursorPos;

	const float width = ImGui::GetContentRegionAvail().x;
	const float height = 52.0f;
	const ImRect total_bb( pos , ImVec2( pos.x + width , pos.y + height ) );

	ImGui::ItemSize( total_bb , 0.0f );
	if ( !ImGui::ItemAdd( total_bb , id ) )
		return false;

	const float railPaddingX = 14.0f;
	const float railY = total_bb.Min.y + 36.0f;
	const float railH = 4.0f;
	const ImRect rail_bb( ImVec2( total_bb.Min.x + railPaddingX , railY ) , ImVec2( total_bb.Max.x - railPaddingX , railY + railH ) );

	bool hovered , held;
	bool pressed = ImGui::ButtonBehavior( total_bb , id , &hovered , &held );

	bool value_changed = false;
	if ( held || pressed )
	{
		const float mouseX = g.IO.MousePos.x;
		float normalized = ( mouseX - rail_bb.Min.x ) / ( rail_bb.Max.x - rail_bb.Min.x );
		normalized = std::clamp( normalized , 0.0f , 1.0f );
		const float newVal = min + normalized * ( max - min );
		if ( *value != newVal )
		{
			*value = newVal;
			value_changed = true;
			ImGui::MarkItemEdited( id );
		}
	}

	const bool isAstolfo = ( Settings::Misc::Theme == 1 );
	const ImVec4 accentCol = isAstolfo ? ImVec4( 1.00f , 0.28f , 0.62f , 1.0f ) : ImVec4( 0.22f , 0.85f , 0.48f , 1.0f );

	ImDrawList* drawList = window->DrawList;

	// Card Background
	const ImU32 cardBg = hovered ? IM_COL32( 255 , 255 , 255 , 12 ) : IM_COL32( 255 , 255 , 255 , 6 );
	drawList->AddRectFilled( total_bb.Min , total_bb.Max , cardBg , 8.0f );

	// Title Label
	drawList->AddText( ImVec2( total_bb.Min.x + 14.0f , total_bb.Min.y + 9.0f ) , IM_COL32( 235 , 240 , 245 , 230 ) , label );

	// Formatted Value Text
	char valBuffer[ 32 ];
	sprintf_s( valBuffer , format ? format : "%.0f" , *value );
	const ImVec2 valSize = ImGui::CalcTextSize( valBuffer );
	drawList->AddText( ImVec2( total_bb.Max.x - valSize.x - 14.0f , total_bb.Min.y + 9.0f ) , ImGui::ColorConvertFloat4ToU32( accentCol ) , valBuffer );

	// Inactive Rail
	drawList->AddRectFilled( rail_bb.Min , rail_bb.Max , IM_COL32( 38 , 42 , 52 , 255 ) , 2.5f );

	// Active Progress Rail
	const float progress = std::clamp( ( *value - min ) / ( max - min ) , 0.0f , 1.0f );
	const float grabX = rail_bb.Min.x + progress * ( rail_bb.Max.x - rail_bb.Min.x );
	drawList->AddRectFilled( rail_bb.Min , ImVec2( grabX , rail_bb.Max.y ) , ImGui::ColorConvertFloat4ToU32( accentCol ) , 2.5f );

	// Grab Knob
	const float grabRadius = ( hovered || held ) ? 6.0f : 5.0f;
	drawList->AddCircleFilled( ImVec2( grabX , rail_bb.Min.y + railH * 0.5f ) , grabRadius , IM_COL32( 255 , 255 , 255 , 255 ) );

	return value_changed;
}

auto CAndromedaMenu::RenderCombo( const char* label , int* current_item , const char* const items[] , int items_count , bool disabled , const char* custom_preview ) -> bool
{
	const float availW = ImGui::GetContentRegionAvail().x;
	const float rowH = 40.0f;
	const ImVec2 pos = ImGui::GetCursorScreenPos();

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	drawList->AddRectFilled( pos , ImVec2( pos.x + availW , pos.y + rowH ) , IM_COL32( 255 , 255 , 255 , disabled ? 4 : 6 ) , 8.0f );

	// Label Text
	const float textY = pos.y + ( rowH - ImGui::GetTextLineHeight() ) * 0.5f;
	const ImU32 labelColor = disabled ? IM_COL32( 170 , 175 , 185 , 160 ) : IM_COL32( 235 , 240 , 245 , 230 );
	drawList->AddText( ImVec2( pos.x + 14.0f , textY ) , labelColor , label );

	// Correctly Anchored Dropdown Box
	const float comboW = 165.0f;
	ImGui::SetCursorScreenPos( ImVec2( pos.x + availW - comboW - 10.0f , pos.y + 6.0f ) );
	ImGui::SetNextItemWidth( comboW );

	char comboId[ 64 ];
	sprintf_s( comboId , "##Combo_%s" , label );

	const char* previewText = custom_preview
		? custom_preview
		: ( ( *current_item >= 0 && *current_item < items_count ) ? items[ *current_item ] : "Select" );

	if ( disabled )
	{
		ImGui::BeginDisabled( true );
	}

	ImGui::PushStyleVar( ImGuiStyleVar_FrameRounding , 6.0f );
	ImGui::PushStyleVar( ImGuiStyleVar_FramePadding , ImVec2( 10.0f , 5.0f ) );
	ImGui::PushStyleVar( ImGuiStyleVar_PopupRounding , 8.0f );
	ImGui::PushStyleVar( ImGuiStyleVar_ItemSpacing , ImVec2( 6.0f , 4.0f ) );

	bool value_changed = false;
	if ( ImGui::BeginCombo( comboId , previewText , ImGuiComboFlags_HeightRegular ) )
	{
		for ( int i = 0; i < items_count; i++ )
		{
			const bool is_selected = ( *current_item == i );
			if ( ImGui::Selectable( items[ i ] , is_selected ) )
			{
				*current_item = i;
				value_changed = true;
			}
			if ( is_selected )
				ImGui::SetItemDefaultFocus();
		}
		ImGui::EndCombo();
	}

	ImGui::PopStyleVar( 4 );

	if ( disabled )
	{
		ImGui::EndDisabled();
	}

	// Advance cursor to the next item cleanly
	ImGui::SetCursorScreenPos( ImVec2( pos.x , pos.y + rowH + 6.0f ) );

	return value_changed;
}

auto GetAndromedaMenu() -> CAndromedaMenu*
{
	return &g_CAndromedaMenu;
}
