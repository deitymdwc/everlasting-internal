#pragma once

#include <Common/Common.hpp>

#include <Dota2/SDK/Types/CEntityData.hpp>

struct ID3D11ShaderResourceView;

class CVisibleByEnemy final
{
public:
	auto OnInit() -> void;

public:
	auto OnDraw() -> void;

private:
	bool m_bOffsetsValid = false;
	bool m_bTextureLoaded = false;

	uint32_t m_offTeamNum = 0;
	uint32_t m_offGameSceneNode = 0;
	uint32_t m_offVecAbsOrigin = 0;
	uint32_t m_offDormant = 0;
	uint32_t m_offDayVisionRange = 0;
	uint32_t m_offNightVisionRange = 0;
	uint32_t m_offLifeState = 0;

	ID3D11ShaderResourceView* m_pTexture = nullptr;
};

auto GetVisibleByEnemy() -> CVisibleByEnemy*;
