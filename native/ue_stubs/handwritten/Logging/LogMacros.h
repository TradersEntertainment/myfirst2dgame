// Logging/LogMacros.h - UE_LOG and the log-category macros (facts entry "Logging", KNOWN).
// Handwritten. Format mode: printf format attribute. Wide mode: TEXT literal required and
// class-type arguments (an FString without '*') rejected.
#pragma once

#include "_stub/base.h"

namespace ELogVerbosity
{
	enum Type : uint8
	{
		NoLogging = 0,
		Fatal,
		Error,
		Warning,
		Display,
		Log,
		Verbose,
		VeryVerbose,
		All = VeryVerbose,
	};
}

struct FLogCategoryBase
{
};

namespace stub_log
{
#ifdef STUB_FORMAT_MODE
	void log_impl(const FLogCategoryBase& Category, ELogVerbosity::Type Verbosity, const TCHAR* Fmt, ...)
		__attribute__((format(printf, 3, 4)));
#else
	template <std::size_t N, class... Types>
	void log_impl(const FLogCategoryBase& Category, ELogVerbosity::Type Verbosity, const TCHAR (&Fmt)[N], [[maybe_unused]] Types... Args)
	{
		static_assert((stub_detail::is_vararg_ok_v<Types> && ...),
			"UE_LOG: argument is not a number/pointer/enum (FString needs *Str)");
		(void)Category;
		(void)Verbosity;
		(void)Fmt;
	}
#endif
}

#define DECLARE_LOG_CATEGORY_EXTERN(CategoryName, DefaultVerbosity, CompileTimeVerbosity) \
	extern FLogCategoryBase CategoryName; \
	static_assert(sizeof(::ELogVerbosity::DefaultVerbosity) == sizeof(::ELogVerbosity::CompileTimeVerbosity), "verbosity")

#define DEFINE_LOG_CATEGORY(CategoryName) FLogCategoryBase CategoryName{}

#define UE_LOG(CategoryName, Verbosity, Format, ...) \
	::stub_log::log_impl(CategoryName, ::ELogVerbosity::Verbosity, Format __VA_OPT__(,) __VA_ARGS__)
