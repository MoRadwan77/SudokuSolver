#pragma once


#include <cstddef>
#include <cstdint>
#include <array>

using i8 = std::int8_t ;
using i32 = std::int32_t ;
using i64 = std::int64_t ;

using u8 = std::uint8_t ;
using u32 = std::uint32_t ;
using u64 = std::uint64_t ;

using usize = std::size_t ;

using Board = std::array<std::array<u32,9>,9> ;

enum class Difficulty { Easy, Medium, Hard, Expert };
