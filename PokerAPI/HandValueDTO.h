#pragma once
#include <cstdint>

struct HandValueDTO
{
	std::int32_t rank;
	std::int32_t tieBreakers[5];
};