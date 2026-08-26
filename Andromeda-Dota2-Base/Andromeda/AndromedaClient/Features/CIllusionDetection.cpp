#include "CIllusionDetection.hpp"

#include <Dota2/SDK/SDK.hpp>
#include <Dota2/SDK/Interface/CGameEntitySystem.hpp>
#include <Dota2/SDK/CSchemaOffset.hpp>
#include <Dota2/SDK/Math/Math.hpp>

#include <ImGui/imgui.h>
#include <AndromedaClient/Settings/Settings.hpp>

static CIllusionDetection g_CIllusionDetection{};

namespace
{
#define READ_MEMBER( address , offset , type ) *reinterpret_cast<type*>( reinterpret_cast<uintptr_t>( address ) + static_cast<uintptr_t>( offset ) )

	constexpr int HERO_ID_MORPHLING = 10;
	constexpr int HERO_ID_MEEPO = 77;
	constexpr int HERO_ID_ARC_WARDEN = 113;

	constexpr size_t MAX_MODIFIERS = 4096;

	constexpr ImU32 ILLUSION_BOX_COLOR = IM_COL32( 80 , 160 , 255 , 200 );
	constexpr float ILLUSION_BOX_SIZE = 20.0f;
}

auto CIllusionDetection::OnInit() -> void
{
	m_offTeamNum = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_iTeamNum" );
	m_offBIsIllusion = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_bIsIllusion" );
	m_offBIsClone = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_bIsClone" );
	m_offModifierManager = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_ModifierManager" );
	m_offHReplicatingOtherHeroModel = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC_Hero" , "m_hReplicatingOtherHeroModel" );
	m_offIHeroID = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC_Hero" , "m_iHeroID" );
	m_offGameSceneNode = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_pGameSceneNode" );
	m_offVecAbsOrigin = GetSchemaOffset()->GetOffset( "CGameSceneNode" , "m_vecAbsOrigin" );

	m_bOffsetsValid =
		m_offTeamNum != 0 &&
		m_offGameSceneNode != 0 &&
		m_offVecAbsOrigin != 0;

	if ( !m_bOffsetsValid )
		DEV_LOG( "[IllusionDetection] schema offsets not found\n" );
}

auto CIllusionDetection::OnDraw() -> void
{
	if ( !Settings::Visual::IllusionDetection )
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

	const auto LocalTeam = READ_MEMBER( pLocalHero , m_offTeamNum , uint8_t );

	const auto HighestEntityIndex = pEntitySystem->GetHighestEntityIndex();

	for ( auto idx = 0; idx <= HighestEntityIndex; idx++ )
	{
		__try
		{
			auto pEntity = pEntitySystem->GetBaseEntity( idx );

			if ( !pEntity )
				continue;

			if ( !IsHeroEntity( pEntity ) )
				continue;

			auto pHero = reinterpret_cast<C_DOTA_BaseNPC_Hero*>( pEntity );

			if ( READ_MEMBER( pHero , m_offTeamNum , uint8_t ) == LocalTeam )
				continue;

			if ( !IsIllusion( pHero ) )
				continue;

			auto ppSceneNode = reinterpret_cast<uintptr_t*>( reinterpret_cast<uintptr_t>( pHero ) + m_offGameSceneNode );
			if ( !ppSceneNode || !*ppSceneNode )
				continue;

			auto pSceneNode = *ppSceneNode;

			auto pWorldPos = reinterpret_cast<Vector3*>( pSceneNode + m_offVecAbsOrigin );
			if ( !pWorldPos || ( pWorldPos->m_x == 0.0f && pWorldPos->m_y == 0.0f && pWorldPos->m_z == 0.0f ) )
				continue;

			ImVec2 screenPos;
			if ( !Math::WorldToScreen( *pWorldPos , screenPos ) )
				continue;

			pDrawList->AddRect(
				ImVec2( screenPos.x - ILLUSION_BOX_SIZE , screenPos.y - ILLUSION_BOX_SIZE ) ,
				ImVec2( screenPos.x + ILLUSION_BOX_SIZE , screenPos.y + ILLUSION_BOX_SIZE ) ,
				ILLUSION_BOX_COLOR , 0.0f , 0 , 2.0f );
		}
		__except ( EXCEPTION_EXECUTE_HANDLER )
		{
			continue;
		}
	}
}

auto CIllusionDetection::IsHeroEntity( C_BaseEntity* pEntity ) -> bool
{
	auto pBinding = pEntity->GetSchemaClassBinding();

	if ( !pBinding )
		return false;

	const auto szBindingName = pBinding->m_bindingName();

	if ( !szBindingName )
		return false;

	return strstr( szBindingName , "Hero" ) != nullptr;
}

auto CIllusionDetection::IsIllusion( C_DOTA_BaseNPC_Hero* pHero ) -> bool
{
	if ( m_offBIsIllusion != 0 )
	{
		if ( READ_MEMBER( pHero , m_offBIsIllusion , bool ) )
			return true;
	}

	if ( m_offHReplicatingOtherHeroModel != 0 )
	{
		const auto hReplicating = READ_MEMBER( pHero , m_offHReplicatingOtherHeroModel , uint32_t );

		if ( hReplicating != INVALID_EHANDLE_INDEX )
		{
			if ( m_offIHeroID != 0 )
			{
				switch ( READ_MEMBER( pHero , m_offIHeroID , int ) )
				{
					case HERO_ID_MEEPO:
					{
						if ( m_offBIsClone != 0 )
							return !READ_MEMBER( pHero , m_offBIsClone , bool );
						break;
					}
					case HERO_ID_MORPHLING:
					{
						return !HasModifier( pHero , "modifier_morphling_replicate" );
					}
					case HERO_ID_ARC_WARDEN:
					{
						return !HasModifier( pHero , "modifier_arc_warden_tempest_double" );
					}
					default:
					{
						return true;
					}
				}
			}
		}
	}

	return false;
}

auto CIllusionDetection::HasModifier( C_DOTA_BaseNPC_Hero* pHero , const char* szModifierName ) -> bool
{
	if ( m_offModifierManager == 0 )
		return false;

	auto pModifierManager = READ_MEMBER( pHero , m_offModifierManager , uintptr_t );

	if ( !pModifierManager )
		return false;

	auto ModifierCount = *reinterpret_cast<size_t*>( pModifierManager + 0x10 );
	auto ModifiersList = *reinterpret_cast<uintptr_t*>( pModifierManager + 0x18 );

	if ( !ModifiersList || !ModifierCount || ModifierCount > MAX_MODIFIERS )
		return false;

	for ( size_t i = 0; i < ModifierCount; i++ )
	{
		const auto pModifier = *reinterpret_cast<uintptr_t*>( ModifiersList + i * sizeof( uintptr_t ) );

		if ( !pModifier )
			continue;

		const auto szName = *reinterpret_cast<const char**>( pModifier + 0x28 );

		if ( !szName )
			continue;

		if ( strcmp( szName , szModifierName ) == 0 )
			return true;
	}

	return false;
}

auto GetIllusionDetection() -> CIllusionDetection*
{
	return &g_CIllusionDetection;
}
