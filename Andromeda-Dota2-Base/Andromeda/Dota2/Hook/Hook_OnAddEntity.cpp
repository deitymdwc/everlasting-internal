#include "Hook_OnAddEntity.hpp"

#include <Dota2/SDK/Types/CEntityData.hpp>

auto Hook_OnAddEntity( CGameEntitySystem* pCGameEntitySystem , CEntityInstance* pInst , CHandle handle ) -> void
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
					DEV_LOG( "Hook_OnAddEntity: %s\n" , szName );
			}
		}
		__except ( EXCEPTION_EXECUTE_HANDLER )
		{
		}
	}

	return OnAddEntity_o( pCGameEntitySystem , pInst , handle );
}
