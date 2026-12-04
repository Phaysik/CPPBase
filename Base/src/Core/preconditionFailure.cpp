/*! @file preconditionFailure.cpp
	@brief Contains the implementation of the precondition failure reporting function
	@date --/--/----
	@since x.x.x
	@version x.x.x
	@author Matthew Moore
*/

#include <cstdlib>
#include <print>

#include "Core/precondition.h"

namespace Project::Core
{
	void preconditionFailure(const char *const expression, const std::source_location location) noexcept
	{
		std::println(stderr,
					 "Precondition failed: {}\n"
					 "  Function: {}\n"
					 "  File: {}\n"
					 "  Line: {}",
					 expression, location.function_name(), location.file_name(), location.line());
		std::abort();
	}
} // namespace Project::Core