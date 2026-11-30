/*! @file precondition.test.cpp
	@brief Tests for the precondition and preconditionFailure functions.
	@date --/--/----
	@since x.x.x
	@version x.x.x
	@author Matthew Moore
*/

#include "Core/precondition.h"

#include <csignal>
#include <fcntl.h>
#include <source_location>
#include <string>
#include <unistd.h>

#include "Core/precondition.testHelper.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_all.hpp>
#include <sys/wait.h>

using Project::Core::precondition;
using Project::Core::preconditionFailure;
using Project::Testing::ChildResult;
using Project::Testing::runInChild;

// NOLINTBEGIN(misc-const-correctness,cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers,readability-function-cognitive-complexity)

SCENARIO("preconditionFailure")
{
	GIVEN("an expression and a source location")
	{
		WHEN("reporting the failure")
		{
			ChildResult result{runInChild([] { preconditionFailure("value > 0", std::source_location::current()); })};

			REQUIRE(result.mForked);

			THEN("the process aborts")
			{
				CHECK(result.mSignaled);
				CHECK((result.mSignal == SIGABRT));
			}

			THEN("the failed expression and location are written to stderr")
			{
				CHECK_THAT(result.mStderr, Catch::Matchers::ContainsSubstring("Precondition failed: value > 0"));
				CHECK_THAT(result.mStderr, Catch::Matchers::ContainsSubstring("precondition.test.cpp"));
			}
		}
	}
}

SCENARIO("precondition")
{
	GIVEN("a satisfied condition")
	{
		WHEN("checking the precondition in-process")
		{
			int value{2};
			precondition(0 < value, "0 < value");

			THEN("execution continues")
			{
				CHECK((value == 2));
			}
		}

		WHEN("checking the precondition in a child process")
		{
			int value{2};
			ChildResult result{runInChild([value] { precondition(0 < value, "0 < value"); })};

			REQUIRE(result.mForked);

			THEN("the child exits normally with no output")
			{
				CHECK(result.mExited);
				CHECK((result.mExitCode == 0));
				CHECK(result.mStderr.empty());
			}
		}
	}

	GIVEN("a violated condition")
	{
		WHEN("checking the precondition")
		{
			int value{0};
			ChildResult result{runInChild([value] { precondition(0 < value, "0 < value"); })};

			REQUIRE(result.mForked);

			THEN("the process aborts and reports the expression")
			{
				CHECK(result.mSignaled);
				CHECK((result.mSignal == SIGABRT));
				CHECK_THAT(result.mStderr, Catch::Matchers::ContainsSubstring("Precondition failed: 0 < value"));
			}
		}

		WHEN("checking via PROJECT_PRECONDITION")
		{
			int value{0};
			ChildResult result{runInChild([value] { PROJECT_PRECONDITION(0 < value); })};

			REQUIRE(result.mForked);

			THEN("the stringified expression is reported")
			{
				CHECK((result.mSignal == SIGABRT));
				CHECK_THAT(result.mStderr, Catch::Matchers::ContainsSubstring("Precondition failed: 0 < value"));
			}
		}
	}
}

// NOLINTEND(misc-const-correctness,cppcoreguidelines-avoid-magic-numbers,readability-magic-numbers,readability-function-cognitive-complexity)
