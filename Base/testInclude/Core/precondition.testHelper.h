/*! @file precondition.testHelper.h
	@brief Header file for running tests for the precondition and preconditionFailure functions.
	@date --/--/----
	@since x.x.x
	@version x.x.x
	@author Matthew Moore
*/

#ifndef TEST_INCLUDE_CORE_PRECONDITION_TEST_HELPER_H
#define TEST_INCLUDE_CORE_PRECONDITION_TEST_HELPER_H

#include <array>
#include <csignal>
#include <cstdio>
#include <functional>
#include <string>
#include <utility>

#include "Core/attributeMacros.h"

#if ATTR_ONLY_LINUX || ATTR_ONLY_MACOS
	#include <fcntl.h>
	#include <unistd.h>

	#include <sys/wait.h>
#endif

#if ATTR_ONLY_LINUX
	#include <sys/prctl.h>
#endif

#ifdef PC_COVERAGE
// Weak refs would not pull these from the static libgcov archive, so declare them strongly.
// NOLINTBEGIN(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming)
extern "C" void __gcov_dump();
extern "C" void __gcov_reset();

// NOLINTEND(bugprone-reserved-identifier,cert-dcl37-c,cert-dcl51-cpp,readability-identifier-naming)
#endif

namespace Project::Testing
{
	namespace Detail
	{
		inline void flushCoverage() noexcept
		{
#ifdef PC_COVERAGE
			__gcov_dump();
#endif
		}

		inline void resetCoverage() noexcept
		{
#ifdef PC_COVERAGE
			__gcov_reset();
#endif
		}

		// abort() skips gcov's exit-time flush, so write counters before letting the signal terminate the child.
		inline void flushCoverageAndReraise(const int signalNumber) noexcept
		{
			flushCoverage();
			static_cast<void>(std::signal(signalNumber, SIG_DFL));
			static_cast<void>(std::raise(signalNumber));
		}
	} // namespace Detail

	/*! @brief Outcome of running a callable in a forked child process. */
	struct ChildResult
	{
		public:
			bool mForked{false};
			bool mSignaled{false};
			int mSignal{0};
			bool mExited{false};
			int mExitCode{0};
			std::string mStderr{};
	};

	/*! @brief Runs @p body in a forked child with stderr captured; the child exits with 0 if @p body returns. */
	template <typename Body>
	ChildResult runInChild(Body &&body)
	{
		ChildResult result;
		std::array<int, 2> pipeFds{};

		if (pipe2(pipeFds.data(), O_CLOEXEC) != 0)
		{
			return result;
		}

		// Flush so buffered parent output is not duplicated in the child.
		const int flushResult{std::fflush(nullptr)};

		if (flushResult != 0)
		{
			result.mExitCode = 1;
			return result;
		}

		const pid_t childPid{fork()};

		if (childPid < 0)
		{
			close(pipeFds.at(0));
			close(pipeFds.at(1));
			return result;
		}

		if (childPid == 0)
		{
			close(pipeFds.at(0));
			dup2(pipeFds.at(1), STDERR_FILENO);
			close(pipeFds.at(1));

#if ATTR_ONLY_LINUX
			// Piped core_pattern handlers (e.g. WSL, apport) ignore RLIMIT_CORE and take seconds per abort.
			static_cast<void>(prctl(PR_SET_DUMPABLE, 0));
#endif

			// Drop counters inherited from the parent so they are not double-counted.
			Detail::resetCoverage();
			static_cast<void>(std::signal(SIGABRT, Detail::flushCoverageAndReraise));

			std::invoke(std::forward<Body>(body));

			Detail::flushCoverage();
			_exit(0); // Skip Catch2 and static destructors in the child.
		}

		result.mForked = true;
		close(pipeFds.at(1));

		const int bufferSize{256};

		std::array<char, bufferSize> buffer{};
		ssize_t bytesRead{0};

		while ((bytesRead = read(pipeFds.at(0), buffer.data(), buffer.size())) > 0)
		{
			result.mStderr.append(buffer.data(), static_cast<std::size_t>(bytesRead));
		}

		close(pipeFds.at(0));

		int waitStatus{0};
		waitpid(childPid, &waitStatus, 0);

		result.mSignaled = WIFSIGNALED(waitStatus);
		result.mSignal = result.mSignaled ? WTERMSIG(waitStatus) : 0;
		result.mExited = WIFEXITED(waitStatus);
		result.mExitCode = result.mExited ? WEXITSTATUS(waitStatus) : 0;

		return result;
	}
} // namespace Project::Testing

#endif
