/*! @file random.cpp
	@brief Contains the function definitions for creating a random number generator
	@date --/--/----
	@since x.x.x
	@version x.x.x
	@author Matthew Moore
*/

#include "Utility/Random/random.h"

#include <chrono>

namespace Project::Utility::Random
{
	std::mt19937 Random::generate() noexcept
	{
		std::random_device randomDevice{};
		std::seed_seq seedSequence{
			static_cast<std::seed_seq::result_type>(std::chrono::steady_clock::now().time_since_epoch().count()),
			randomDevice(),
			randomDevice(),
			randomDevice(),
			randomDevice(),
			randomDevice(),
			randomDevice(),
			randomDevice(),
		};

		return std::mt19937{seedSequence};
	}
} // namespace Project::Utility::Random