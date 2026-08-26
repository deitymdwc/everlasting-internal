#include "CVisibleByEnemy.hpp"
#include "VasZametili.hpp"

#include <Dota2/SDK/SDK.hpp>
#include <Dota2/SDK/Interface/CGameEntitySystem.hpp>
#include <Dota2/SDK/CSchemaOffset.hpp>
#include <Dota2/SDK/Math/Math.hpp>

#include <ImGui/imgui.h>
#include <stb/stb_image.h>
#include <d3d11.h>
#include <cmath>
#include <AndromedaClient/Settings/Settings.hpp>
#include <AndromedaClient/CAndromedaGUI.hpp>

static CVisibleByEnemy g_CVisibleByEnemy{};

namespace
{
#define READ_MEMBER( address , offset , type ) *reinterpret_cast<type*>( reinterpret_cast<uintptr_t>( address ) + static_cast<uintptr_t>( offset ) )

	constexpr float DEFAULT_HERO_VISION_RANGE = 1800.0f;
}

auto CVisibleByEnemy::OnInit() -> void
{
	m_offTeamNum = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_iTeamNum" );
	m_offGameSceneNode = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_pGameSceneNode" );
	m_offVecAbsOrigin = GetSchemaOffset()->GetOffset( "CGameSceneNode" , "m_vecAbsOrigin" );
	m_offDormant = GetSchemaOffset()->GetOffset( "CGameSceneNode" , "m_bDormant" );
	m_offDayVisionRange = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_iDayTimeVisionRange" );
	m_offNightVisionRange = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_iNightTimeVisionRange" );
	m_offLifeState = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_lifeState" );

	m_bOffsetsValid =
		m_offTeamNum != 0 &&
		m_offGameSceneNode != 0 &&
		m_offVecAbsOrigin != 0;
}

auto CVisibleByEnemy::OnDraw() -> void
{
	if ( !Settings::Visual::VisibleByEnemy )
		return;

	if ( !ImGui::GetCurrentContext() )
		return;

	auto pDrawList = ImGui::GetForegroundDrawList();
	if ( !pDrawList || !m_bOffsetsValid )
		return;

	auto pEntitySystem = SDK::Interfaces::GameEntitySystem();
	if ( !pEntitySystem )
		return;

	auto pLocalController = CGameEntitySystem::GetLocalPlayerController();
	if ( !pLocalController )
		return;

	auto pLocalHero = pLocalController->m_hAssignedHero().Get<C_DOTA_BaseNPC_Hero>();
	if ( !pLocalHero )
		return;

	const auto LocalTeam = READ_MEMBER( pLocalHero , m_offTeamNum , uint8 );
	const int EnemyTeam = ( LocalTeam == 2 ) ? 3 : 2;

	auto ppLocalSceneNode = reinterpret_cast<uintptr_t*>( reinterpret_cast<uintptr_t>( pLocalHero ) + m_offGameSceneNode );
	if ( !ppLocalSceneNode || !*ppLocalSceneNode )
		return;

	auto pLocalSceneNode = *ppLocalSceneNode;

	if ( m_offDormant != 0 )
	{
		const auto bDormant = *reinterpret_cast<bool*>( pLocalSceneNode + m_offDormant );
		if ( bDormant )
			return;
	}

	auto pLocalPos = reinterpret_cast<Vector3*>( pLocalSceneNode + m_offVecAbsOrigin );
	if ( !pLocalPos || ( pLocalPos->m_x == 0.0f && pLocalPos->m_y == 0.0f && pLocalPos->m_z == 0.0f ) )
		return;

	bool bVisibleByEnemy = false;

	const auto HighestEntityIndex = pEntitySystem->GetHighestEntityIndex();

	for ( auto idx = 1; idx <= HighestEntityIndex; idx++ )
	{
		__try
		{
			if ( bVisibleByEnemy )
				break;

			auto pEntity = pEntitySystem->GetBaseEntity( idx );
			if ( !pEntity || pEntity == pLocalHero )
				continue;

			const auto TeamNum = READ_MEMBER( pEntity , m_offTeamNum , uint8 );
			if ( TeamNum != EnemyTeam )
				continue;

			auto pBinding = pEntity->GetSchemaClassBinding();
			if ( !pBinding )
				continue;

			const auto szName = pBinding->m_bindingName();
			if ( !szName )
				continue;

			if ( !strstr( szName , "Hero" ) )
				continue;

			if ( m_offLifeState != 0 )
			{
				const auto LifeState = READ_MEMBER( pEntity , m_offLifeState , uint8 );
				if ( LifeState != 0 )
					continue;
			}

			auto ppSceneNode = reinterpret_cast<uintptr_t*>( reinterpret_cast<uintptr_t>( pEntity ) + m_offGameSceneNode );
			if ( !ppSceneNode || !*ppSceneNode )
				continue;

			auto pSceneNode = *ppSceneNode;

			if ( m_offDormant != 0 )
			{
				const auto bDormant = *reinterpret_cast<bool*>( pSceneNode + m_offDormant );
				if ( bDormant )
					continue;
			}

			auto pEnemyPos = reinterpret_cast<Vector3*>( pSceneNode + m_offVecAbsOrigin );
			if ( !pEnemyPos || ( pEnemyPos->m_x == 0.0f && pEnemyPos->m_y == 0.0f && pEnemyPos->m_z == 0.0f ) )
				continue;

			float visionRange = DEFAULT_HERO_VISION_RANGE;

			if ( m_offDayVisionRange != 0 && m_offNightVisionRange != 0 )
			{
				const auto DayVision = READ_MEMBER( pEntity , m_offDayVisionRange , int );
				const auto NightVision = READ_MEMBER( pEntity , m_offNightVisionRange , int );
				const auto MaxVision = ( DayVision > NightVision ) ? DayVision : NightVision;

				if ( MaxVision > 0 && MaxVision < 10000 )
					visionRange = static_cast<float>( MaxVision );
			}

			const float dx = pLocalPos->m_x - pEnemyPos->m_x;
			const float dy = pLocalPos->m_y - pEnemyPos->m_y;
			const float dz = pLocalPos->m_z - pEnemyPos->m_z;
			const float dist = std::sqrt( dx * dx + dy * dy + dz * dz );

			if ( dist <= visionRange )
				bVisibleByEnemy = true;
		}
		__except ( EXCEPTION_EXECUTE_HANDLER )
		{
			continue;
		}
	}

	if ( !bVisibleByEnemy )
		return;

	if ( !m_bTextureLoaded )
	{
		int texW = 0 , texH = 0;
		unsigned char* pixels = stbi_load_from_memory(
			VasZametili::Data , static_cast<int>( VasZametili::DataSize ) ,
			&texW , &texH , nullptr , 4 );

		if ( pixels )
		{
			D3D11_TEXTURE2D_DESC desc = {};
			desc.Width = texW;
			desc.Height = texH;
			desc.MipLevels = 1;
			desc.ArraySize = 1;
			desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			desc.SampleDesc.Count = 1;
			desc.Usage = D3D11_USAGE_DEFAULT;
			desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

			D3D11_SUBRESOURCE_DATA initData = {};
			initData.pSysMem = pixels;
			initData.SysMemPitch = texW * 4;

			auto pDevice = GetAndromedaGUI()->GetDevice();
			if ( pDevice )
			{
				ID3D11Texture2D* pTexture = nullptr;
				if ( SUCCEEDED( pDevice->CreateTexture2D( &desc , &initData , &pTexture ) ) )
				{
					D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
					srvDesc.Format = desc.Format;
					srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
					srvDesc.Texture2D.MipLevels = 1;

					pDevice->CreateShaderResourceView( pTexture , &srvDesc , &m_pTexture );
					pTexture->Release();
				}
			}

			stbi_image_free( pixels );
			m_bTextureLoaded = true;
		}
	}

	if ( !m_pTexture )
		return;

	const auto DisplayW = ImGui::GetIO().DisplaySize.x;
	const auto DisplayH = ImGui::GetIO().DisplaySize.y;

	const float scale = 0.25f;
	const float imgW = VasZametili::Width * scale;
	const float imgH = VasZametili::Height * scale;

	const float posX = ( DisplayW - imgW ) * 0.5f;
	const float posY = DisplayH * 0.5f + 80.0f;

	pDrawList->AddImage(
		reinterpret_cast<ImTextureID>( m_pTexture ) ,
		ImVec2( posX , posY ) ,
		ImVec2( posX + imgW , posY + imgH ) );
}

auto GetVisibleByEnemy() -> CVisibleByEnemy*
{
	return &g_CVisibleByEnemy;
}
