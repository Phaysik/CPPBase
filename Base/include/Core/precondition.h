/*! @file precondition.h
	@brief Contains utilities for enforcing function preconditions
	@date --/--/----
	@since x.x.x
	@version x.x.x
	@author Matthew Moore
*/

#ifndef INCLUDE_CORE_PRECONDITION_H
#define INCLUDE_CORE_PRECONDITION_H

#include <cstdlib>
#include <print>
#include <source_location>

#include "Core/attributeMacros.h"

namespace Project::Core
{
	/*! @brief Enforces a precondition, terminating the program if the condition is not satisfied
		@param[in] condition The condition that must be satisfied
		@param[in] expression The string representation of the condition
		@param[in] location The source location where the precondition is evaluated
		@since x.x.x
		@version x.x.x
	*/
	inline void precondition(const bool condition, const char *const expression,
							 const std::source_location location = std::source_location::current()) noexcept
	{
		if (!condition)
		{
			std::println(stderr,
						 "Precondition failed: {}\n"
						 "  Function: {}\n"
						 "  File: {}\n"
						 "  Line: {}",
						 expression, location.function_name(), location.file_name(), location.line());

			std::abort();
		}
	}
} // namespace Project::Core

#if ATTR_ONLY_CLANG
	#pragma clang diagnostic push
	#pragma clang diagnostic ignored "-Wunused-macros"
#endif

/*! @brief Evaluates a precondition and reports the failed expression and source location
	@param[in] cond The condition that must be satisfied
	@since x.x.x
	@version x.x.x
*/
#define PC_PRECONDITION(cond) ::Project::Core::precondition((cond), #cond)

#if ATTR_ONLY_CLANG
	#pragma clang diagnostic pop
#endif

#endif
