#pragma once

#include <Common/Common.hpp>

namespace Settings
{
	namespace Camera
	{
		inline auto Distance = 1200.f; // Default
	}
	namespace Visual
	{
		inline auto IllusionDetection = false;
		inline auto LastHitIndicator = false;
		inline auto HPManaIndicator = false;
		inline auto VisibleByEnemy = false;
	}
	namespace Misc
	{
		inline auto Picture = 0;
		inline auto Theme = 0;
	}
	namespace Menu
	{
		inline auto MenuAlpha = 200;
		inline auto MenuStyle = 0;
	}
}
