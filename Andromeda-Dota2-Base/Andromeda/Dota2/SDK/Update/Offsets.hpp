#pragma once

// Check -> CGameEntitySystem_OnAddEntity 15 vmt index -> "FF 81 ? ? ? ? 48 85 D2"
// Updated from D:/offsets (source2-dumper, build 48, 2026-08-24): dwGameEntitySystem_highestEntityIndex
static constexpr auto OFFSET_CGameEntitySystem_GetHighestEntityIndex = 0x2090;

// Check -> Hook_OnCreateMove -> "44 8B B0 ? ? ? ? 41 8B D6"
static constexpr auto OFFSET_CUserCmdArray_m_nSequenceNumber = 0x5460;

// From D:/offsets (source2-dumper, build 48, 2026-08-24): client.dll!dwViewMatrix ( VMatrix world_to_screen )
static constexpr auto OFFSET_ClientDLL_ViewMatrix = 0x61B5EA0;
