#pragma once

#include <Common/Common.hpp>
#include <vector>

#include <Dota2/SDK/Types/CEntityData.hpp>

class CIllusionDetection final
{
public:
	auto OnInit() -> void;

public:
	auto OnDraw() -> void;

private:
	auto IsHeroEntity( C_BaseEntity* pEntity ) -> bool;
	auto IsIllusion( C_DOTA_BaseNPC_Hero* pHero ) -> bool;
	auto HasModifier( C_DOTA_BaseNPC_Hero* pHero , const char* szModifierName ) -> bool;

private:
	bool m_bOffsetsValid = false;

	uint32_t m_offTeamNum = 0;
	uint32_t m_offBIsIllusion = 0;
	uint32_t m_offBIsClone = 0;
	uint32_t m_offModifierManager = 0;
	uint32_t m_offHReplicatingOtherHeroModel = 0;
	uint32_t m_offIHeroID = 0;
	uint32_t m_offGameSceneNode = 0;
	uint32_t m_offVecAbsOrigin = 0;
};

auto GetIllusionDetection() -> CIllusionDetection*;
