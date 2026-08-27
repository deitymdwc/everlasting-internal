#include "CAndromedaClient.hpp"
#include "CAndromedaGUI.hpp"

#include <Dota2/SDK/SDK.hpp>
#include <Dota2/SDK/Interface/CGameEntitySystem.hpp>
#include <Dota2/SDK/Interface/IVEngineClient2.hpp>

#include <AndromedaClient/Fonts/CFontManager.hpp>
#include <AndromedaClient/Features/CIllusionDetection.hpp>
#include <AndromedaClient/Features/CLastHitIndicator.hpp>
#include <AndromedaClient/Features/CPictureOverlay.hpp>
#include <AndromedaClient/Features/CVisibleByEnemy.hpp>
#include <AndromedaClient/Settings/CConfig.hpp>
#include <AndromedaClient/GUI/CAndromedaMenu.hpp>
#include <AndromedaClient/Settings/Settings.hpp>

static CAndromedaClient g_CAndromedaClient{};

auto CAndromedaClient::OnInit() -> void
{
	GetConfig()->Load();
	auto LocalPLayer = -1;
	auto Width = 0;
	auto Height = 0;

	SDK::Interfaces::EngineToClient()->GetLocalPlayer( LocalPLayer );
	SDK::Interfaces::EngineToClient()->GetScreenSize( Width , Height );

	DEV_LOG( "%i , %i , %i\n" , LocalPLayer , Width , Height );

	if ( dota_camera_distance.Search() )
		DEV_LOG( "[dota_camera_distance] Found !\n" );

	if ( dota_camera_fog_end.Search() )
		DEV_LOG( "[dota_camera_fog_end] Found !\n" );

	if ( dota_camera_farplane.Search() )
		DEV_LOG( "[dota_camera_farplane] Found !\n" );

	GetIllusionDetection()->OnInit();
	GetLastHitIndicator()->OnInit();
	GetVisibleByEnemy()->OnInit();
}

auto CAndromedaClient::SetCameraDistance( float Distance ) -> void
{
	static float* force_dota_camera_distance = reinterpret_cast<float*>( dota_camera_distance.GetFunction() );
	static float* force_dota_camera_fog_end = reinterpret_cast<float*>( dota_camera_fog_end.GetFunction() );
	static float* force_dota_camera_farplane = reinterpret_cast<float*>( dota_camera_farplane.GetFunction() );

	if( force_dota_camera_distance )
		*force_dota_camera_distance = Distance;

	if ( force_dota_camera_fog_end )
	{
		*force_dota_camera_fog_end = 10000.f;
		force_dota_camera_fog_end[-1] = 10000.f;
	}

	if ( force_dota_camera_farplane )
		*force_dota_camera_farplane = 10000.f;
}

auto CAndromedaClient::OnRender() -> void
{
	GetIllusionDetection()->OnDraw();
	GetLastHitIndicator()->OnDraw();
	GetVisibleByEnemy()->OnDraw();

	const bool bMenuVisible = GetAndromedaGUI()->IsVisible() || GetAndromedaMenu()->m_fMenuAlpha > 0.f;

	if ( bMenuVisible )
		GetAndromedaMenu()->OnRenderMenu();

	GetPictureOverlay()->OnRender();

	static bool bPrevVisible = false;
	if ( bMenuVisible && !bPrevVisible )
		GetConfig()->Save();
	bPrevVisible = bMenuVisible;

	GetFontManager()->FirstInitFonts();
	GetFontManager()->m_VerdanaFont.DrawString( 1 , 1 , ImColor( 255 , 255 , 0 ) , FW1_LEFT , XorStr( CHEAT_NAME ) );
}

auto CAndromedaClient::OnCreateMove( CDOTAInput* pCDOTAInput , CUserCmd* pCUserCmd ) -> void
{

}

auto GetAndromedaClient() -> CAndromedaClient*
{
	return &g_CAndromedaClient;
}
