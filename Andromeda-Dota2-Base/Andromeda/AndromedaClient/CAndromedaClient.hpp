#pragma once

#include <Common/Common.hpp>

#include <Dota2/CBasePattern.hpp>
#include <Dota2/CHook_Loader.hpp>

class CDOTAInput;
class CUserCmd;

class IAndromedaClient
{
public:
	virtual void OnRender() = 0;
	virtual void OnCreateMove( CDOTAInput* pCDOTAInput , CUserCmd* pCUserCmd ) = 0;
};

class CAndromedaClient final : public IAndromedaClient
{
public:
	auto OnInit() -> void;

public:
	auto SetCameraDistance( float Distance ) -> void;

public:
	virtual void OnRender() override;
	virtual void OnCreateMove( CDOTAInput* pCDOTAInput , CUserCmd* pCUserCmd ) override;

private:
	CBasePattern dota_camera_distance = { XorStr( "dota_camera_distance" ) , XorStr( "48 8D 05 ? ? ? ? F3 0F 10 00 F3 0F 11 83 58 01 00 00" ) , XorStr( CLIENT_DLL ) , 0 , eBasePatternSearchType::SEARCH_TYPE_PTR2 };
	CBasePattern dota_camera_fog_end = { XorStr( "dota_camera_fog_end" ) , XorStr( "48 8D 05 ? ? ? ? F3 0F 10 00 45 0F 57 C0" ) , XorStr( CLIENT_DLL ) , 0 , eBasePatternSearchType::SEARCH_TYPE_PTR2 };
	CBasePattern dota_camera_farplane = { XorStr( "dota_camera_farplane" ) , XorStr( "F3 0F 11 05 ? ? ? ? 48 83 C4 ? C3" ) , XorStr( CLIENT_DLL ) , 0 , eBasePatternSearchType::SEARCH_TYPE_MOV_PTR };
};

auto GetAndromedaClient() -> CAndromedaClient*;
