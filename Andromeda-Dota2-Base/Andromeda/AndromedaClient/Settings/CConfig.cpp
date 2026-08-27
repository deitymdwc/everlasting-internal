#include "CConfig.hpp"
#include "Settings.hpp"

#include <Common/Include/Config.hpp>
#include <shlobj.h>

static CConfig g_Config{};

auto CConfig::Load() -> void
{
	CreateDirectoryA( "C:\\" , nullptr );
	CreateDirectoryA( "C:\\everlasting.hook" , nullptr );
	CreateDirectoryA( CONFIG_DIR , nullptr );

	FILE* pFile = nullptr;
	fopen_s( &pFile , CONFIG_PATH , "rb" );

	if ( !pFile )
		return;

	uint32_t magic = 0 , version = 0;

	fread( &magic , sizeof( uint32_t ) , 1 , pFile );
	fread( &version , sizeof( uint32_t ) , 1 , pFile );

	if ( magic != CONFIG_MAGIC || ( version != 1 && version != CONFIG_VERSION ) )
	{
		fclose( pFile );
		return;
	}

	fread( &Settings::Camera::Distance , sizeof( float ) , 1 , pFile );
	fread( &Settings::Visual::IllusionDetection , sizeof( bool ) , 1 , pFile );
	fread( &Settings::Visual::LastHitIndicator , sizeof( bool ) , 1 , pFile );
	fread( &Settings::Visual::HPManaIndicator , sizeof( bool ) , 1 , pFile );
	fread( &Settings::Visual::VisibleByEnemy , sizeof( bool ) , 1 , pFile );
	fread( &Settings::Misc::Picture , sizeof( int ) , 1 , pFile );

	if ( version >= 2 )
		fread( &Settings::Misc::Theme , sizeof( int ) , 1 , pFile );

	if ( Settings::Misc::Theme < 0 || Settings::Misc::Theme > 1 )
		Settings::Misc::Theme = 0;

	fclose( pFile );
}

auto CConfig::Save() -> void
{
	CreateDirectoryA( "C:\\" , nullptr );
	CreateDirectoryA( "C:\\everlasting.hook" , nullptr );
	CreateDirectoryA( CONFIG_DIR , nullptr );

	FILE* pFile = nullptr;
	fopen_s( &pFile , CONFIG_PATH , "wb" );

	if ( !pFile )
		return;

	uint32_t magic = CONFIG_MAGIC;
	uint32_t version = CONFIG_VERSION;

	fwrite( &magic , sizeof( uint32_t ) , 1 , pFile );
	fwrite( &version , sizeof( uint32_t ) , 1 , pFile );

	fwrite( &Settings::Camera::Distance , sizeof( float ) , 1 , pFile );
	fwrite( &Settings::Visual::IllusionDetection , sizeof( bool ) , 1 , pFile );
	fwrite( &Settings::Visual::LastHitIndicator , sizeof( bool ) , 1 , pFile );
	fwrite( &Settings::Visual::HPManaIndicator , sizeof( bool ) , 1 , pFile );
	fwrite( &Settings::Visual::VisibleByEnemy , sizeof( bool ) , 1 , pFile );
	fwrite( &Settings::Misc::Picture , sizeof( int ) , 1 , pFile );
	fwrite( &Settings::Misc::Theme , sizeof( int ) , 1 , pFile );

	fclose( pFile );
}

auto GetConfig() -> CConfig*
{
	return &g_Config;
}
