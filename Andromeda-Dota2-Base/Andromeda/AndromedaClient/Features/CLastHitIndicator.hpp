#pragma once

#include <Common/Common.hpp>

#include <Dota2/SDK/Types/CEntityData.hpp>

class CLastHitIndicator final
{
public:
	auto OnInit() -> void;

public:
	auto OnDraw() -> void;

private:
	auto GetEntityHealth( C_BaseEntity* pEntity ) -> int;
	auto GetLocalHeroDamage() -> int;

private:
	bool m_bOffsetsValid = false;

	uint32_t m_offHealth = 0;
	uint32_t m_offMaxHealth = 0;
	uint32_t m_offMana = 0;
	uint32_t m_offMaxMana = 0;
	uint32_t m_offDamageMin = 0;
	uint32_t m_offDamageMax = 0;
	uint32_t m_offGameSceneNode = 0;
	uint32_t m_offVecAbsOrigin = 0;
	uint32_t m_offTeamNum = 0;
	uint32_t m_offOldHealth = 0;
	uint32_t m_offLifeState = 0;
	uint32_t m_offDormant = 0;
};

auto GetLastHitIndicator() -> CLastHitIndicator*;
