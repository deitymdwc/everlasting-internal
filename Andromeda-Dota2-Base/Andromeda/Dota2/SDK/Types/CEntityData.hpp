#pragma once

#include <Common/Common.hpp>

#include "CBaseTypes.hpp"
#include "CHandle.hpp"
#include "Color_t.hpp"
#include "CUtlMemory.hpp"
#include "CUtlString.hpp"
#include "CUtlSymbol.hpp"
#include "CUtlSymbolLarge.hpp"
#include "CUtlVector.hpp"
#include "CStrongHandle.hpp"
#include "CUtlStringToken.hpp"

#include <Dota2/SDK/Math/Math.hpp>
#include <Dota2/SDK/Update/Offsets.hpp>
#include <Dota2/SDK/CSchemaOffset.hpp>
#include <Dota2/SDK/Interface/CShemaSystemSDK.hpp>

class IHandleEntity
{
public:
	virtual ~IHandleEntity() {}
};

class CEntityIdentity
{
public:
	SCHEMA_OFFSET_CUSTOM( pBaseEntity , 0x0 , C_BaseEntity* );
	SCHEMA_OFFSET_CUSTOM( Handle , 0x10 , CHandle );

public:
	SCHEMA_OFFSET( "CEntityIdentity" , "m_name" , Name , CUtlSymbolLarge );
	SCHEMA_OFFSET( "CEntityIdentity" , "m_designerName" , DesingerName , CUtlSymbolLarge );

private:
	PAD( 0x70 );
};

class CGameSceneNode
{
public:
	SCHEMA_OFFSET( "CGameSceneNode" , "m_vecAbsOrigin" , m_vecAbsOrigin , Vector3 );
};

class CEntityInstance : public IHandleEntity
{
public:
	auto GetSchemaClassBinding() -> CSchemaClassBinding*
	{
		CSchemaClassBinding* pBinding = nullptr;

		VirtualFn( void )( CEntityInstance* , CSchemaClassBinding** );
		vget< Fn >( this , SDK::VMT_Index::CSchemaSystem::SchemaClassInfo )( this , &pBinding );

		return pBinding;
	}

public:
	SCHEMA_OFFSET( "CEntityInstance" , "m_pEntity" , pEntityIdentity , CEntityIdentity* );
};

class C_BaseEntity : public CEntityInstance
{
public:
	SCHEMA_OFFSET( "C_BaseEntity" , "m_iTeamNum" , m_iTeamNum , uint8 );
	SCHEMA_OFFSET( "C_BaseEntity" , "m_iHealth" , m_iHealth , int32 );
	SCHEMA_OFFSET( "C_BaseEntity" , "m_iMaxHealth" , m_iMaxHealth , int32 );

	PSCHEMA_OFFSET( "C_BaseEntity" , "m_pGameSceneNode" , m_pGameSceneNode , CGameSceneNode );
};


class C_BaseModelEntity : public C_BaseEntity
{
public:
	SCHEMA_OFFSET( "C_BaseModelEntity" , "m_bUseClientOverrideTint" , m_bUseClientOverrideTint , bool );
	SCHEMA_OFFSET( "C_BaseModelEntity" , "m_ClientOverrideTint" , m_ClientOverrideTint , uint32_t );
};

class C_DOTA_BaseNPC : public C_BaseModelEntity
{
public:
	SCHEMA_OFFSET( "C_DOTA_BaseNPC" , "m_bIsClone" , m_bIsClone , bool );
	SCHEMA_OFFSET( "C_DOTA_BaseNPC" , "m_bHasClientSeenIllusionModifier" , m_bHasClientSeenIllusionModifier , bool );
	SCHEMA_OFFSET( "C_DOTA_BaseNPC" , "m_iDamageMin" , m_iDamageMin , int32 );
	SCHEMA_OFFSET( "C_DOTA_BaseNPC" , "m_iDamageMax" , m_iDamageMax , int32 );
	SCHEMA_OFFSET( "C_DOTA_BaseNPC" , "m_iBaseDamageMin" , m_iBaseDamageMin , int32 );
	SCHEMA_OFFSET( "C_DOTA_BaseNPC" , "m_iBaseDamageMax" , m_iBaseDamageMax , int32 );
	PSCHEMA_OFFSET( "C_DOTA_BaseNPC" , "m_ModifierManager" , m_pModifierManager , void );
};

class C_DOTA_BaseNPC_Hero : public C_DOTA_BaseNPC
{
public:
	SCHEMA_OFFSET( "C_DOTA_BaseNPC_Hero" , "m_hReplicatingOtherHeroModel" , m_hReplicatingOtherHeroModel , CHandle );
	SCHEMA_OFFSET( "C_DOTA_BaseNPC_Hero" , "m_iHeroID" , m_iHeroID , int );
};

class CBasePlayerController : public C_BaseEntity
{
public:

};

class C_DOTAPlayerController : public CBasePlayerController
{
public:
	SCHEMA_OFFSET( "C_DOTAPlayerController" , "m_hAssignedHero" , m_hAssignedHero , CHandle ); // C_DOTA_BaseNPC_Hero
};

class C_DOTACameraBounds : public C_BaseEntity
{
public:
	SCHEMA_OFFSET( "C_DOTACameraBounds" , "m_vecBoundsMin" , m_vecBoundsMin , Vector3 );
	SCHEMA_OFFSET( "C_DOTACameraBounds" , "m_vecBoundsMax" , m_vecBoundsMax , Vector3 );
};
