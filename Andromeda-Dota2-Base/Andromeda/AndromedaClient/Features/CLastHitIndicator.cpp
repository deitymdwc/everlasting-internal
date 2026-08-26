#include "CLastHitIndicator.hpp"

#include <Dota2/SDK/SDK.hpp>
#include <Dota2/SDK/Interface/CGameEntitySystem.hpp>
#include <Dota2/SDK/CSchemaOffset.hpp>
#include <Dota2/SDK/Math/Math.hpp>

#include <ImGui/imgui.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <AndromedaClient/Settings/Settings.hpp>

static CLastHitIndicator g_CLastHitIndicator{};

namespace
{
#define READ_MEMBER( address , offset , type ) *reinterpret_cast<type*>( reinterpret_cast<uintptr_t>( address ) + static_cast<uintptr_t>( offset ) )

	constexpr float LASTHIT_RING_RADIUS = 18.0f;
	constexpr float LASTHIT_RING_THICKNESS = 2.5f;
	constexpr ImU32 LASTHIT_RING_COLOR = IM_COL32( 255 , 255 , 0 , 255 );
	constexpr ImU32 HP_TEXT_COLOR = IM_COL32( 255 , 50 , 50 , 255 );
	constexpr ImU32 MANA_TEXT_COLOR = IM_COL32( 50 , 120 , 255 , 255 );
	constexpr ImU32 OUTLINE_COLOR = IM_COL32( 0 , 0 , 0 , 255 );
	constexpr float OUTLINE_THICKNESS = 1.0f;

	void AddTextOutline( ImDrawList* pDrawList , const ImVec2& pos , ImU32 textColor , const char* szText )
	{
		for ( float dx = -OUTLINE_THICKNESS; dx <= OUTLINE_THICKNESS; dx += 1.0f )
		{
			for ( float dy = -OUTLINE_THICKNESS; dy <= OUTLINE_THICKNESS; dy += 1.0f )
			{
				if ( dx == 0.0f && dy == 0.0f )
					continue;
				pDrawList->AddText( ImVec2( pos.x + dx , pos.y + dy ) , OUTLINE_COLOR , szText );
			}
		}
		pDrawList->AddText( pos , textColor , szText );
	}
}

auto CLastHitIndicator::OnInit() -> void
{
	m_offHealth = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_iHealth" );
	m_offMaxHealth = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_iMaxHealth" );
	m_offMana = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_flMana" );
	m_offMaxMana = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_flMaxMana" );
	m_offOldHealth = GetSchemaOffset()->GetOffset( "C_BaseModelEntity" , "m_iOldHealth" );
	m_offDamageMin = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_iDamageMin" );
	m_offDamageMax = GetSchemaOffset()->GetOffset( "C_DOTA_BaseNPC" , "m_iDamageMax" );
	m_offGameSceneNode = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_pGameSceneNode" );
	m_offVecAbsOrigin = GetSchemaOffset()->GetOffset( "CGameSceneNode" , "m_vecAbsOrigin" );
	m_offTeamNum = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_iTeamNum" );
	m_offLifeState = GetSchemaOffset()->GetOffset( "C_BaseEntity" , "m_lifeState" );
	m_offDormant = GetSchemaOffset()->GetOffset( "CGameSceneNode" , "m_bDormant" );

	m_bOffsetsValid =
		m_offHealth != 0 &&
		m_offMaxHealth != 0 &&
		m_offGameSceneNode != 0 &&
		m_offVecAbsOrigin != 0 &&
		m_offTeamNum != 0;
}

auto CLastHitIndicator::OnDraw() -> void
{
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
	const auto LocalDamage = GetLocalHeroDamage();

	std::vector<C_DOTA_BaseNPC_Hero*> EnemyHeroes;
	EnemyHeroes.reserve( 10 );

	const auto HighestEntityIndex = pEntitySystem->GetHighestEntityIndex();

	for ( auto idx = 0; idx <= HighestEntityIndex; idx++ )
	{
		auto pEntity = pEntitySystem->GetBaseEntity( idx );
		if ( !pEntity )
			continue;

		auto pBinding = pEntity->GetSchemaClassBinding();
		if ( !pBinding || !pBinding->m_bindingName() )
			continue;

		if ( strcmp( pBinding->m_bindingName() , "C_DOTAPlayerController" ) != 0 )
			continue;

		auto pController = reinterpret_cast<C_DOTAPlayerController*>( pEntity );

		auto pHero = pController->m_hAssignedHero().Get<C_DOTA_BaseNPC_Hero>();
		if ( !pHero )
			continue;

		const auto HeroTeam = READ_MEMBER( pHero , m_offTeamNum , uint8 );
		if ( HeroTeam == LocalTeam || HeroTeam == 0 )
			continue;

		EnemyHeroes.push_back( pHero );
	}

	for ( auto pHero : EnemyHeroes )
	{
		if ( m_offLifeState != 0 )
		{
			const auto LifeState = READ_MEMBER( pHero , m_offLifeState , uint8 );
			if ( LifeState != 0 )
				continue;
		}

		auto ppGameSceneNode = reinterpret_cast<uintptr_t*>( reinterpret_cast<uintptr_t>( pHero ) + m_offGameSceneNode );
		if ( !ppGameSceneNode || !*ppGameSceneNode )
			continue;

		auto pSceneNode = *ppGameSceneNode;

		if ( m_offDormant != 0 )
		{
			const auto bDormant = *reinterpret_cast<bool*>( pSceneNode + m_offDormant );
			if ( bDormant )
				continue;
		}

		auto pWorldPos = reinterpret_cast<Vector3*>( pSceneNode + m_offVecAbsOrigin );
		if ( !pWorldPos || ( pWorldPos->m_x == 0.0f && pWorldPos->m_y == 0.0f && pWorldPos->m_z == 0.0f ) )
			continue;

		const auto Health = GetEntityHealth( pHero );
		const auto MaxHealth = READ_MEMBER( pHero , m_offMaxHealth , int );

		if ( Health <= 0 || MaxHealth <= 0 || Health > 40000 )
			continue;

		ImVec2 screenPos;
		if ( !Math::WorldToScreen( *pWorldPos , screenPos ) )
			continue;

		if ( Settings::Visual::HPManaIndicator )
		{
			char szHP[32];
			snprintf( szHP , sizeof( szHP ) , "%d/%d" , Health , MaxHealth );

			ImVec2 textSize = ImGui::CalcTextSize( szHP );
			float textX = screenPos.x - textSize.x * 0.5f;
			float textY = screenPos.y - 70.0f;

			AddTextOutline( pDrawList , ImVec2( textX , textY ) , HP_TEXT_COLOR , szHP );

			if ( m_offMana != 0 && m_offMaxMana != 0 )
			{
				const auto Mana = static_cast<int>( READ_MEMBER( pHero , m_offMana , float ) );
				const auto MaxMana = static_cast<int>( READ_MEMBER( pHero , m_offMaxMana , float ) );

				if ( MaxMana > 0 )
				{
					char szMana[32];
					snprintf( szMana , sizeof( szMana ) , "%d/%d" , Mana , MaxMana );

					ImVec2 manaSize = ImGui::CalcTextSize( szMana );
					float manaX = screenPos.x - manaSize.x * 0.5f;
					float manaY = textY + textSize.y + 2.0f;

					AddTextOutline( pDrawList , ImVec2( manaX , manaY ) , MANA_TEXT_COLOR , szMana );
				}
			}
		}

		if ( Settings::Visual::LastHitIndicator && LocalDamage > 0 && Health <= LocalDamage )
		{
			pDrawList->AddCircleFilled( screenPos , LASTHIT_RING_RADIUS , IM_COL32( 255 , 255 , 0 , 40 ) );
			pDrawList->AddCircle( screenPos , LASTHIT_RING_RADIUS , LASTHIT_RING_COLOR , 32 , LASTHIT_RING_THICKNESS );

			const char* szText = "LastHit";
			ImVec2 textSize = ImGui::CalcTextSize( szText );
			pDrawList->AddText( ImVec2( screenPos.x - textSize.x * 0.5f , screenPos.y + LASTHIT_RING_RADIUS + 2.0f ) , LASTHIT_RING_COLOR , szText );
		}
	}
}

auto CLastHitIndicator::GetEntityHealth( C_BaseEntity* pEntity ) -> int
{
	__try
	{
		if ( !pEntity )
			return 0;

		auto hp = READ_MEMBER( pEntity , m_offHealth , int );

		if ( hp > 0 )
			return hp;

		auto oldhp = READ_MEMBER( pEntity , m_offOldHealth , int );

		if ( oldhp > 0 )
			return oldhp;

		return 0;
	}
	__except ( EXCEPTION_EXECUTE_HANDLER )
	{
		return 0;
	}
}

auto CLastHitIndicator::GetLocalHeroDamage() -> int
{
	__try
	{
		auto pLocalController = CGameEntitySystem::GetLocalPlayerController();
		if ( !pLocalController )
			return 0;

		auto pLocalHero = pLocalController->m_hAssignedHero().Get<C_DOTA_BaseNPC_Hero>();
		if ( !pLocalHero )
			return 0;

		auto damageMin = READ_MEMBER( pLocalHero , m_offDamageMin , int );
		auto damageMax = READ_MEMBER( pLocalHero , m_offDamageMax , int );

		return ( damageMin + damageMax ) / 2;
	}
	__except ( EXCEPTION_EXECUTE_HANDLER )
	{
		return 0;
	}
}

auto GetLastHitIndicator() -> CLastHitIndicator*
{
	return &g_CLastHitIndicator;
}
