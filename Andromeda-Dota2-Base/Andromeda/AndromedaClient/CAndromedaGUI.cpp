#include "CAndromedaGUI.hpp"
#include "byte_array.h"

#include <cmath>
#include <shlobj.h>

#include <ImGui/imgui_impl_win32.h>
#include <ImGui/imgui_impl_dx11.h>

#include <DllLauncher.hpp>
#include <Common/Helpers/StringHelper.hpp>

#include <AndromedaClient/CAndromedaClient.hpp>
#include <AndromedaClient/Settings/Settings.hpp>
#include <AndromedaClient/Features/CPictureOverlay.hpp>
#include <AndromedaClient/Settings/CConfig.hpp>

static CAndromedaGUI g_AndromedaGUI{};

IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler( HWND hwnd , UINT msg , WPARAM wParam , LPARAM lParam );

auto CAndromedaGUI::OnInit( IDXGISwapChain* pSwapChain ) -> void
{
	DXGI_SWAP_CHAIN_DESC SwapChainDesc{};

	if ( FAILED( pSwapChain->GetDevice( IID_PPV_ARGS( &m_pDevice ) ) ) )
	{
		DEV_LOG( "[error] CAndromedaGUI::OnInit: #1\n" );
		return;
	}

	m_pDevice->GetImmediateContext( &m_pDeviceContext );

	if ( FAILED( pSwapChain->GetDesc( &SwapChainDesc ) ) )
	{
		DEV_LOG( "[error] CAndromedaGUI::OnInit: #2\n" );
		return;
	}

	m_hCS2Window = SwapChainDesc.OutputWindow;
	m_pImGuiContext = ImGui::CreateContext();

	CreateDirectoryA( "C:\\" , nullptr );
	CreateDirectoryA( "C:\\everlasting.hook" , nullptr );
	CreateDirectoryA( CONFIG_DIR , nullptr );

	m_GuiFile = CONFIG_PATH;

	if ( !m_pFreeType_Font )
		m_pFreeType_Font = new FreeTypeBuild();

	ImGui::SetCurrentContext( m_pImGuiContext );

	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = m_GuiFile.c_str();
	io.LogFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
	io.BackendFlags |= ImGuiBackendFlags_HasSetMousePos;

	ImGui_ImplWin32_Init( m_hCS2Window );
	ImGui_ImplDX11_Init( m_pDevice , m_pDeviceContext );

	InitFont();
	UpdateStyle();

	m_WndProc_o = (WNDPROC)SetWindowLongPtrA( m_hCS2Window , GWLP_WNDPROC , (LONG_PTR)GUI_WndProc );
	m_bInit = true;
}

auto CAndromedaGUI::OnDestroy() -> void
{
	GetConfig()->Save();

	if ( m_hCS2Window && m_WndProc_o )
		SetWindowLongPtrA( m_hCS2Window , GWLP_WNDPROC , (LONG_PTR)m_WndProc_o );

	m_bVisible = false;

	if ( m_pFreeType_Font )
	{
		delete m_pFreeType_Font;
		m_pFreeType_Font = nullptr;
	}

	ClearRenderTargetView();

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();

	if ( m_pImGuiContext )
	{
		ImGui::DestroyContext( m_pImGuiContext );
		m_pImGuiContext = nullptr;
	}

	m_bInit = false;
}

auto CAndromedaGUI::InitFont() -> void
{
	ImGuiIO& io = ImGui::GetIO();
	io.Fonts->Clear();

	static const ImWchar Ranges[] =
	{
		0x0020, 0x00FF, // Basic Latin + Latin Supplement
		0x0400, 0x052F, // Cyrillic + Cyrillic Supplement
		0x2DE0, 0x2DFF, // Cyrillic Extended-A
		0xA640, 0xA69F, // Cyrillic Extended-B
		0,
	};

	ImFontConfig cfg;
	cfg.OversampleH = 3;
	cfg.OversampleV = 2;
	cfg.RasterizerMultiply = 1.0f;
	cfg.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_LightHinting;

	// Font 0: Bold font for headers & titles (Soft & Smooth)
	io.Fonts->AddFontFromMemoryTTF( (void*)PTRootUIBold , 150404 , 15.5f , &cfg , Ranges );
	// Font 1: Medium font for standard widgets & controls
	io.Fonts->AddFontFromMemoryTTF( (void*)PTRootUIMedium , 147968 , 14.0f , &cfg , Ranges );
	// Font 2: Small font for subtitles & tags
	io.Fonts->AddFontFromMemoryTTF( (void*)PTRootUIMedium , 147968 , 12.0f , &cfg , Ranges );
}

void CAndromedaGUI::OnPresent( IDXGISwapChain* pSwapChain )
{
	if ( !m_bInit )
		OnInit( pSwapChain );
	else
		OnRender( pSwapChain );
}

void CAndromedaGUI::OnResizeBuffers( IDXGISwapChain* pSwapChain )
{
	ClearRenderTargetView();
}
 
void CAndromedaGUI::OnRender( IDXGISwapChain* pSwapChain )
{
	if ( m_pFreeType_Font && m_pFreeType_Font->PreNewFrame() )
	{
		ImGui_ImplDX11_InvalidateDeviceObjects();
		ImGui_ImplDX11_CreateDeviceObjects();
	}
	else
	{
		if ( !m_pRenderTargetView )
		{
			ID3D11Texture2D* pBackBuffer = nullptr;
			if ( SUCCEEDED( pSwapChain->GetBuffer( 0 , IID_PPV_ARGS( &pBackBuffer ) ) ) )
			{
				m_pDevice->CreateRenderTargetView( pBackBuffer , nullptr , &m_pRenderTargetView );
				pBackBuffer->Release();
			}
		}

		if ( !m_pRenderTargetView )
			return;

		ImGui::SetCurrentContext( m_pImGuiContext );

		ID3D11RenderTargetView* pPrevRTV = nullptr;
		ID3D11DepthStencilView* pPrevDSV = nullptr;
		m_pDeviceContext->OMGetRenderTargets( 1 , &pPrevRTV , &pPrevDSV );
		m_pDeviceContext->OMSetRenderTargets( 1 , &m_pRenderTargetView , nullptr );

		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		UpdateAnimatedStyle();
		GetAndromedaClient()->OnRender();

		ImGui::EndFrame();
		ImGui::Render();

		ImGui_ImplDX11_RenderDrawData( ImGui::GetDrawData() );

		m_pDeviceContext->OMSetRenderTargets( 1 , &pPrevRTV , pPrevDSV );
		if ( pPrevRTV ) pPrevRTV->Release();
		if ( pPrevDSV ) pPrevDSV->Release();
	}
}

auto CAndromedaGUI::OnReopenGUI() -> void
{
	m_bVisible = !m_bVisible;

	ImGuiIO& io = ImGui::GetIO();
	io.MouseDrawCursor = m_bVisible;

	if ( m_bVisible )
	{
		if ( m_vecMousePosSave.x <= 0.f && m_vecMousePosSave.y <= 0.f )
			m_vecMousePosSave = io.DisplaySize * 0.5f;

		io.MousePos = m_vecMousePosSave;
	}
	else
	{
		m_vecMousePosSave = io.MousePos;
	}
}

LRESULT WINAPI CAndromedaGUI::GUI_WndProc( HWND hwnd , UINT uMsg , WPARAM wParam , LPARAM lParam )
{
	if ( uMsg == WM_QUIT || uMsg == WM_CLOSE || uMsg == WM_DESTROY )
	{
		GetDllLauncher()->OnDestroy();
		return CallWindowProcA( GetAndromedaGUI()->m_WndProc_o , hwnd , uMsg , wParam , lParam );
	}

	if ( GetAndromedaGUI()->m_bInit )
	{
		if ( uMsg == WM_KEYUP && wParam == VK_INSERT )
			GetAndromedaGUI()->OnReopenGUI();

		if ( GetAndromedaGUI()->IsVisible() )
		{
			ImGui_ImplWin32_WndProcHandler( hwnd , uMsg , wParam , lParam );

			switch ( uMsg )
			{
				case WM_LBUTTONDOWN: case WM_LBUTTONUP:
				case WM_RBUTTONDOWN: case WM_RBUTTONUP:
				case WM_MBUTTONDOWN: case WM_MBUTTONUP:
				case WM_MOUSEMOVE:   case WM_MOUSEWHEEL:
				case WM_KEYDOWN:     case WM_KEYUP:
				case WM_CHAR:
					return true;
			}
		}
	}

	return CallWindowProcA( GetAndromedaGUI()->m_WndProc_o , hwnd , uMsg , wParam , lParam );
}

auto CAndromedaGUI::SetDefaultStyle() -> void
{
	auto& style = ImGui::GetStyle();
	auto& colors = style.Colors;

	style.WindowBorderSize = 0.0f;
	style.FrameBorderSize = 0.0f;
	style.WindowPadding = ImVec2( 0.f , 0.f );
	style.FramePadding = ImVec2( 10.f , 6.f );
	style.ItemSpacing = ImVec2( 8.f , 6.f );
	style.ItemInnerSpacing = ImVec2( 6.f , 6.f );
	style.WindowRounding = 12.0f;
	style.FrameRounding = 6.0f;
	style.PopupRounding = 8.0f;
	style.GrabRounding = 6.0f;
	style.ScrollbarSize = 5.0f;
	style.ScrollbarRounding = 10.0f;

	const ImVec4 bg         = ImVec4( 0.075f , 0.082f , 0.110f , 0.98f );
	const ImVec4 frameBg    = ImVec4( 0.110f , 0.125f , 0.170f , 1.00f );
	const ImVec4 textLight  = ImVec4( 0.92f , 0.94f , 0.97f , 1.00f );
	const ImVec4 textDim    = ImVec4( 0.48f , 0.52f , 0.60f , 1.00f );
	const ImVec4 accent     = ImVec4( 0.22f , 0.85f , 0.48f , 1.00f );
	const ImVec4 accentDark = ImVec4( 0.16f , 0.65f , 0.36f , 1.00f );

	colors[ImGuiCol_Text]                  = textLight;
	colors[ImGuiCol_TextDisabled]          = textDim;
	colors[ImGuiCol_WindowBg]              = bg;
	colors[ImGuiCol_ChildBg]               = ImVec4( 0.09f , 0.10f , 0.14f , 0.0f );
	colors[ImGuiCol_PopupBg]               = ImVec4( 0.095f , 0.105f , 0.145f , 0.99f );
	colors[ImGuiCol_Border]                = ImVec4( 0.18f , 0.22f , 0.28f , 0.50f );
	colors[ImGuiCol_BorderShadow]          = ImVec4( 0.00f , 0.00f , 0.00f , 0.00f );
	colors[ImGuiCol_FrameBg]               = frameBg;
	colors[ImGuiCol_FrameBgHovered]        = ImVec4( 0.14f , 0.17f , 0.24f , 1.00f );
	colors[ImGuiCol_FrameBgActive]         = ImVec4( 0.17f , 0.20f , 0.28f , 1.00f );
	colors[ImGuiCol_TitleBg]               = bg;
	colors[ImGuiCol_TitleBgActive]         = bg;
	colors[ImGuiCol_CheckMark]             = accent;
	colors[ImGuiCol_SliderGrab]            = accent;
	colors[ImGuiCol_SliderGrabActive]      = ImVec4( 0.30f , 0.95f , 0.58f , 1.00f );
	colors[ImGuiCol_Button]                = frameBg;
	colors[ImGuiCol_ButtonHovered]         = accentDark;
	colors[ImGuiCol_ButtonActive]          = accent;
	colors[ImGuiCol_Header]                = ImVec4( 0.14f , 0.17f , 0.24f , 0.80f );
	colors[ImGuiCol_HeaderHovered]         = ImVec4( 0.18f , 0.22f , 0.30f , 1.00f );
	colors[ImGuiCol_HeaderActive]          = accent;
	colors[ImGuiCol_Separator]             = ImVec4( 0.18f , 0.22f , 0.28f , 0.35f );
	colors[ImGuiCol_ScrollbarBg]           = ImVec4( 0.00f , 0.00f , 0.00f , 0.00f );
	colors[ImGuiCol_ScrollbarGrab]         = ImVec4( 0.22f , 0.26f , 0.34f , 0.60f );
	colors[ImGuiCol_ScrollbarGrabHovered]  = accentDark;
	colors[ImGuiCol_ScrollbarGrabActive]   = accent;
}

auto CAndromedaGUI::SetAstolfoStyle() -> void
{
	auto& style = ImGui::GetStyle();
	auto& colors = style.Colors;

	style.WindowBorderSize = 0.0f;
	style.FrameBorderSize = 0.0f;
	style.WindowPadding = ImVec2( 0.f , 0.f );
	style.FramePadding = ImVec2( 10.f , 6.f );
	style.ItemSpacing = ImVec2( 8.f , 6.f );
	style.ItemInnerSpacing = ImVec2( 6.f , 6.f );
	style.WindowRounding = 14.0f;
	style.FrameRounding = 7.0f;
	style.PopupRounding = 9.0f;
	style.GrabRounding = 7.0f;
	style.ScrollbarSize = 5.0f;
	style.ScrollbarRounding = 10.0f;

	const ImVec4 bg         = ImVec4( 0.090f , 0.040f , 0.080f , 0.98f );
	const ImVec4 frameBg    = ImVec4( 0.160f , 0.075f , 0.135f , 0.85f );
	const ImVec4 textLight  = ImVec4( 1.00f , 0.96f , 0.98f , 1.00f );
	const ImVec4 textDim    = ImVec4( 0.72f , 0.52f , 0.65f , 1.00f );
	const ImVec4 pinkAccent = ImVec4( 1.00f , 0.28f , 0.62f , 1.00f );

	colors[ImGuiCol_Text]                  = textLight;
	colors[ImGuiCol_TextDisabled]          = textDim;
	colors[ImGuiCol_WindowBg]              = bg;
	colors[ImGuiCol_ChildBg]               = ImVec4( 0.13f , 0.05f , 0.11f , 0.0f );
	colors[ImGuiCol_PopupBg]               = ImVec4( 0.145f , 0.055f , 0.125f , 0.99f );
	colors[ImGuiCol_Border]                = ImVec4( 0.85f , 0.28f , 0.60f , 0.25f );
	colors[ImGuiCol_BorderShadow]          = ImVec4( 0.00f , 0.00f , 0.00f , 0.00f );
	colors[ImGuiCol_FrameBg]               = frameBg;
	colors[ImGuiCol_FrameBgHovered]        = ImVec4( 0.24f , 0.09f , 0.19f , 1.00f );
	colors[ImGuiCol_FrameBgActive]         = ImVec4( 0.32f , 0.11f , 0.25f , 1.00f );
	colors[ImGuiCol_CheckMark]             = pinkAccent;
	colors[ImGuiCol_SliderGrab]            = pinkAccent;
	colors[ImGuiCol_SliderGrabActive]      = ImVec4( 1.00f , 0.60f , 0.82f , 1.00f );
	colors[ImGuiCol_Button]                = frameBg;
	colors[ImGuiCol_ButtonHovered]         = ImVec4( 0.85f , 0.22f , 0.52f , 0.90f );
	colors[ImGuiCol_ButtonActive]          = pinkAccent;
	colors[ImGuiCol_Header]                = ImVec4( 0.24f , 0.09f , 0.19f , 0.80f );
	colors[ImGuiCol_HeaderHovered]         = ImVec4( 0.35f , 0.11f , 0.26f , 1.00f );
	colors[ImGuiCol_HeaderActive]          = pinkAccent;
	colors[ImGuiCol_Separator]             = ImVec4( 0.85f , 0.28f , 0.60f , 0.20f );
	colors[ImGuiCol_ScrollbarBg]           = ImVec4( 0.00f , 0.00f , 0.00f , 0.00f );
	colors[ImGuiCol_ScrollbarGrab]         = ImVec4( 0.40f , 0.14f , 0.30f , 0.60f );
	colors[ImGuiCol_ScrollbarGrabHovered]  = pinkAccent;
	colors[ImGuiCol_ScrollbarGrabActive]   = ImVec4( 1.00f , 0.55f , 0.80f , 1.00f );
}

auto CAndromedaGUI::UpdateAnimatedStyle() -> void
{
	if ( Settings::Misc::Theme != 1 )
		return;

	const float shimmer = ( std::sin( static_cast<float>( ImGui::GetTime() ) * 1.8f ) + 1.f ) * 0.5f;
	const ImVec4 pinkDynamic = ImVec4( 1.00f , 0.25f + shimmer * 0.22f , 0.58f + shimmer * 0.25f , 1.00f );

	auto& colors = ImGui::GetStyle().Colors;
	colors[ImGuiCol_CheckMark] = pinkDynamic;
	colors[ImGuiCol_SliderGrabActive] = pinkDynamic;
}

auto CAndromedaGUI::UpdateStyle() -> void
{
	if ( !m_pImGuiContext )
		return;

	ImGui::SetCurrentContext( m_pImGuiContext );
	if ( Settings::Misc::Theme == 1 )
		SetAstolfoStyle();
	else
		SetDefaultStyle();
}

bool CAndromedaGUI::FreeTypeBuild::PreNewFrame()
{
	if ( !WantRebuild )
		return false;

	ImFontAtlas* atlas = ImGui::GetIO().Fonts;

	for ( int n = 0; n < atlas->Sources.Size; n++ )
		( (ImFontConfig*)&atlas->Sources[n] )->RasterizerMultiply = RasterizerMultiply;

#ifdef IMGUI_ENABLE_FREETYPE
	if ( BuildMode == FontBuildMode::FreeType )
	{
		atlas->FontBuilderIO = ImGuiFreeType::GetBuilderForFreeType();
		atlas->FontBuilderFlags = FreeTypeBuilderFlags;
	}
#endif

	atlas->Build();
	WantRebuild = false;

	return true;
}

auto CAndromedaGUI::ClearRenderTargetView() -> void
{
	if ( m_pRenderTargetView )
	{
		m_pRenderTargetView->Release();
		m_pRenderTargetView = nullptr;
	}
}

auto GetAndromedaGUI() -> CAndromedaGUI*
{
	return &g_AndromedaGUI;
}