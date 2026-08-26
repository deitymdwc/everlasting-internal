#include "Hook_OnRemoveEntity.hpp"

#include <Dota2/SDK/Types/CEntityData.hpp>

auto Hook_OnRemoveEntity( CGameEntitySystem* pCGameEntitySystem , CEntityInstance* pInst , CHandle handle ) -> void
{
	if ( pInst )
	{
		__try
		{
			auto pBinding = pInst->GetSchemaClassBinding();
			if ( pBinding )
			{
				auto szName = pBinding->m_bindingName();
				if ( szName )
					DEV_LOG( "Hook_OnRemoveEntity: %s\n" , szName );
			}
		}
		__except ( EXCEPTION_EXECUTE_HANDLER )
		{
		}
	}

	return OnRemoveEntity_o( pCGameEntitySystem , pInst , handle );
}
