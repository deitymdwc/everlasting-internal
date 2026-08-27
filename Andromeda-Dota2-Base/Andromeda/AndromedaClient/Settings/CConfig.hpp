#pragma once

#include <Common/Common.hpp>

class CConfig final
{
public:
	auto Load() -> void;
	auto Save() -> void;

private:
	static constexpr uint32_t CONFIG_MAGIC = 0x45484346;
	static constexpr uint32_t CONFIG_VERSION = 2;
};

auto GetConfig() -> CConfig*;
