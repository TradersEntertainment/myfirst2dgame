// UObject/ObjectPtr.h - TObjectPtr (facts entry "TObjectPtr", KNOWN). Handwritten.
// Converts implicitly to and from T*, like the engine's; TObjectPtr<Derived> -> TObjectPtr<Base>.
#pragma once

#include "_stub/base.h"

template <class T>
class TObjectPtr
{
public:
	TObjectPtr() : Ptr(nullptr) {}
	TObjectPtr(std::nullptr_t) : Ptr(nullptr) {}
	TObjectPtr(T* InPtr) : Ptr(InPtr) {}
	template <class U, class = std::enable_if_t<std::is_convertible_v<U*, T*>>>
	TObjectPtr(const TObjectPtr<U>& Other) : Ptr(Other.Get()) {}

	T* Get() const { return Ptr; }
	T* operator->() const { return Ptr; }
	operator T*() const { return Ptr; }
	TObjectPtr& operator=(T* Other)
	{
		Ptr = Other;
		return *this;
	}

private:
	T* Ptr;
};
