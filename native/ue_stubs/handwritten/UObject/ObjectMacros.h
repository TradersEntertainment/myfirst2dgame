// UObject/ObjectMacros.h - UCLASS / USTRUCT / UPROPERTY / UFUNCTION / GENERATED_BODY
// (facts entry "UObjectMacros", KNOWN). Handwritten.
//
// GENERATED_BODY() works like the engine's: it pastes CURRENT_FILE_ID (defined by the header's
// X.generated.h) with __LINE__, so a header that forgets its .generated.h include fails, and the
// per-line macro written by gen_stubs.py declares Super / ThisClass / StaticClass() and leaves the
// access level PRIVATE, exactly like UHT's output.
#pragma once

#include "_stub/base.h"

#define UCLASS(...)
#define USTRUCT(...)
#define UPROPERTY(...)
#define UFUNCTION(...)

#define STUB_BODY_COMBINE_INNER(A, B, C, D) A##B##C##D
#define STUB_BODY_COMBINE(A, B, C, D) STUB_BODY_COMBINE_INNER(A, B, C, D)
#define GENERATED_BODY(...) STUB_BODY_COMBINE(CURRENT_FILE_ID, _, __LINE__, _GENERATED_BODY)

// Engine-side stand-in for what UHT generates inside an engine UCLASS (stub use only).
#define STUB_ENGINE_UCLASS(TClass, TSuperClass) \
public: \
	using Super = TSuperClass; \
	using ThisClass = TClass; \
	static UClass* StaticClass(); \
	TClass(); \
	TClass(TClass&&) = delete; \
	TClass(const TClass&) = delete;
