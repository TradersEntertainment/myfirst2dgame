// UObject/WeakObjectPtrTemplates.h - TWeakObjectPtr (facts entry "TWeakObjectPtr", KNOWN).
// Handwritten. Declarations only.
#pragma once

#include "_stub/base.h"

template <class T>
struct TWeakObjectPtr
{
public:
	TWeakObjectPtr();
	TWeakObjectPtr(T* Object);
	TWeakObjectPtr(const TWeakObjectPtr& Other);
	TWeakObjectPtr& operator=(const TWeakObjectPtr& Other);
	T* Get() const;
	bool IsValid() const;
	template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>
	TWeakObjectPtr& operator=(U* Object);
};
