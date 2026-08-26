#pragma once

#include <vector>
#include <Common/Common.hpp>

#include <Dota2/SDK/SDK.hpp>
#include <Dota2/CBasePattern.hpp>

#define DECLARATE_CS2_FUNCTION_SDK_FASTCALL(Ret,Function,Param,UsingParam,CallParam)\
inline Ret Function Param\
{\
	using Fn = Ret ( __fastcall* ) UsingParam;\
	Fn Original = reinterpret_cast<Fn>( GetFunctionList()-> Function .GetFunction() );\
	return Original CallParam ;\
}

class CFunctionList final
{
public:
	auto OnInit() -> bool;

public:
	CBasePattern CGameEntitySystem_GetLocalPlayerController = { "CGameEntitySystem::GetLocalPlayerController" , "8B 51 70 83 FA FF 0F 84 ? ? ? ? 4C 8B 05 ? ? ? ? 4D 85 C0 0F 84 ? ? ? ? 83 FA FE 74 30 8B C2 25 FF 7F 00 00 8B C8 48 C1 E8 09 4D 8B 0C C0 4D 85 C9 74 1A 81 E1 FF 01 00 00 48 6B C1 70 49 03 C1 74 0B 33 C9 39 50 10 48 0F 45 C1 EB 04 33 C9 8B C1 48 85 C0 74 4F 48 83 38 00 74 49 4D 85 C0 74 40 83 FA FE 74 30 8B C2 25 FF 7F 00 00 44 8B C8 48 C1 E8 09 4D 8B 14 C0 4D 85 D2 74 19 41 81 E1 FF 01 00 00 49 6B C1 70 49 03 C2 74 09 39 50 10 48 0F 45 C1 EB 03 48 8B C1 48 85 C0 74 03 48 8B 08 48 8B C1 C3" , CLIENT_DLL , 0 , SEARCH_TYPE_NONE };
	CBasePattern GetCUserCmdTick = { "GetCUserCmdTick" , "48 83 EC ? 4C 8B 0D ? ? ? ? 4C 8B DA" , CLIENT_DLL , 0 , SEARCH_TYPE_NONE };
	CBasePattern GetCUserCmdArray = { "GetCUserCmdArray" , "48 89 4C 24 ? 41 56 41 57" , CLIENT_DLL , 0 , SEARCH_TYPE_NONE };
	CBasePattern GetCUserCmdBySequenceNumber = { "GetCUserCmdBySequenceNumber" , "40 53 48 83 EC ? 8B DA E8 ? ? ? ? 4C 8B C0" , CLIENT_DLL , 0 , SEARCH_TYPE_NONE };
};

auto GetFunctionList() -> CFunctionList*;
