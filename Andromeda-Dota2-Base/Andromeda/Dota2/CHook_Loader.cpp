#include "CHook_Loader.hpp"

#include <Common/MemoryEngine.hpp>
#include <MinHook/MinHook.h>

#include <Dota2/Hook/Hook_CreateSwapChain.hpp>
#include <Dota2/Hook/Hook_Present.hpp>
#include <Dota2/Hook/Hook_ResizeBuffers.hpp>

#include <Dota2/Hook/Hook_GetProtoCDOTAGameAccountPlus.hpp>

#include <Dota2/Hook/Hook_OnAddEntity.hpp>
#include <Dota2/Hook/Hook_OnRemoveEntity.hpp>
#include <Dota2/Hook/Hook_OnCreateMove.hpp>

static CHook_Loader g_CHook_Loader{};

auto CHook_Loader::InitalizeMH() -> bool
{
	return MH_Initialize() == MH_OK;
}

auto CHook_Loader::InstallFirstHook() -> bool
{
	m_Hooks.clear();
	m_Hooks.emplace_back( HookData_t
	{
		{ XorStr( "Hook::GetProtoCDOTAGameAccountPlus" ) , XorStr( "48 83 EC ? 48 8B 89 ? ? ? ? 48 85 C9 74 ? BA ? ? ? ? E8 ? ? ? ? 48 85 C0 74 ? 8B 48 ? 85 C9 74 ? 48 8B 40 ? 4C 8D 0D" ) , CLIENT_DLL } , reinterpret_cast<LPVOID>( &Hook_GetProtoCDOTAGameAccountPlus ) , reinterpret_cast<LPVOID*>( &GetProtoCDOTAGameAccountPlus_o )
	} );

	return InstallHooks();
}

auto CHook_Loader::InstallSecondHook() -> bool
{
	m_Hooks.clear();
	/*
	sub_180093DA0 -> PresentOverlay (rcx=SwapChain, edx=SyncInterval, r8d=Flags)
	sub_1800945B0(...): lea rdx,[sub_180093DA0] ... call sub_18008DA00(..., "DXGISwapChain_Present")
	*/
	m_Hooks.emplace_back( HookData_t{ { XorStr( "Hook::PresentOverlay" ) , XorStr( "48 89 5C 24 ? 48 89 6C 24 ? 56 57 41 54 41 56 41 57 48 83 EC ? 41 8B F0 8B EA 4C 8B F9 41 F6 C0 01" ) , GAMEOVERLAYRENDER64_DLL } , reinterpret_cast<LPVOID>( &Hook_Present ) , reinterpret_cast<LPVOID*>( &Present_o ) } );
	/*
	sub_1800941A0 -> ResizeBuffers
	sub_1800945B0(...): lea rdx,[sub_1800941A0] ... call sub_18008DA00(..., "DXGISwapChain_ResizeBuffers")
	*/
	m_Hooks.emplace_back( HookData_t{ { XorStr( "Hook::ResizeBuffers" ) , XorStr( "40 53 55 56 57 41 54 41 56 41 57 48 83 EC ? 44 8B E2" ) , GAMEOVERLAYRENDER64_DLL } , reinterpret_cast<LPVOID>( &Hook_ResizeBuffers ) , reinterpret_cast<LPVOID*>( &ResizeBuffers_o ) } );
	/*
	sub_180094C40 -> CreateSwapChain ("IWrapDXGIFactory::CreateSwapChain called\n")
	pattern hits 3 identical template clones: 0x94900=Factory1, 0x94990=Factory2, 0x94C40=IWrapDXGIFactory -> dwOffset 0x340 pins the last one
	*/
	m_Hooks.emplace_back( HookData_t{ { XorStr( "Hook::CreateSwapChain" ) , XorStr( "40 53 55 56 57 48 83 EC ? 48 8B F9 49 8B F1 48 8D 0D ? ? ? ? 49 8B D8 48 8B EA E8 ? ? ? ? 48 8D 0D ? ? ? ? E8 ? ? ? ? 48 8D 0D ? ? ? ? E8 ? ? ? ? 48 8D 0D ? ? ? ? E8 ? ? ? ? 48 8B 05 ? ? ? ? 4C 8B CE 4C 8B C3 48 8B D5 48 8B CF FF D0 8B D8 85 C0 78 ? 48 85 F6 74 ? 48 83 3E ? 74 ? 48 8B D5 48 8B CE E8 ? ? ? ? 8B C3 48 83 C4 ? 5F 5E 5D 5B C3 CC CC CC CC CC CC CC CC CC CC CC CC CC CC CC 48 83 EC" ) , GAMEOVERLAYRENDER64_DLL , 0x340 , eBasePatternSearchType::SEARCH_TYPE_NONE } , reinterpret_cast<LPVOID>( &Hook_CreateSwapChain ) , reinterpret_cast<LPVOID*>( &CreateSwapChain_o ) } );
	m_Hooks.emplace_back( HookData_t{ { XorStr( "Hook::OnAddEntity" ) , XorStr( "48 89 74 24 ? 57 48 83 EC ? 41 B9 ? ? ? ? 41 8B C0 41 23 C1 48 8B F2 41 83 F8 ? 48 8B F9 44 0F 45 C8 41 81 F9 ? ? ? ? 73 ? FF 81" ) , CLIENT_DLL } , reinterpret_cast<LPVOID>( &Hook_OnAddEntity ) , reinterpret_cast<LPVOID*>( &OnAddEntity_o ) } );
	m_Hooks.emplace_back( HookData_t{ { XorStr( "Hook::OnRemoveEntity" ) , XorStr( "48 89 74 24 ? 57 48 83 EC ? 41 B9 ? ? ? ? 41 8B C0 41 23 C1 48 8B F2 41 83 F8 ? 48 8B F9 44 0F 45 C8 41 81 F9 ? ? ? ? 73 ? FF 89" ) , CLIENT_DLL } , reinterpret_cast<LPVOID>( &Hook_OnRemoveEntity ) , reinterpret_cast<LPVOID*>( &OnRemoveEntity_o ) } );
	m_Hooks.emplace_back( HookData_t{ { XorStr( "Hook::OnCreateMove" ) , XorStr( "85 D2 0F 85 ? ? ? ? 48 8B C4 44 88 40" ) , CLIENT_DLL } , reinterpret_cast<LPVOID>( &Hook_OnCreateMove ) , reinterpret_cast<LPVOID*>( &OnCreateMove_o ) } );

	return InstallHooks();
}

auto CHook_Loader::InstallHooks() -> bool
{
	for ( auto& Hook : m_Hooks )
	{
		while ( !GetModuleHandleA( Hook.m_Pattern.GetDllName() ) )
			   Sleep( 1 );

		if ( !Hook.m_Pattern.Search( Hook.m_bSkipError ) )
		{
			if ( !Hook.m_bSkipError )
				DEV_LOG( "[error] Hook #1 -> '%s'\n" , Hook.m_Pattern.GetPatternName() );

			if ( !Hook.m_bSkipIfNotFound )
				return false;
			else
				continue;
		}

		auto Status = MH_CreateHook( Hook.m_Pattern.GetFunction() , Hook.m_pDetour , Hook.m_pOriginal );

		if ( Status != MH_OK )
		{
			DEV_LOG( "[error] Hook #2 [%i] -> '%s'\n" , Status , Hook.m_Pattern.GetPatternName() );
			return false;
		}
	}

	MH_EnableHook( MH_ALL_HOOKS );

	m_Hooks.clear();

	return true;
}

auto CHook_Loader::DestroyHooks() -> void
{
	MH_DisableHook( MH_ALL_HOOKS );
	MH_RemoveHook( MH_ALL_HOOKS );

	MH_Uninitialize();
}

auto GetHook_Loader() -> CHook_Loader*
{
	return &g_CHook_Loader;
}
