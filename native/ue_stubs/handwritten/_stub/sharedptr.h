// _stub/sharedptr.h - TSharedPtr / TSharedRef (handwritten; members limited to the facts entries
// TSharedPtr and TSharedRef in docs/ue_api_facts.json). Declarations only.
#pragma once

#include "_stub/base.h"

template <class T>
class TSharedRef
{
public:
	TSharedRef(const TSharedRef& Other);
	TSharedRef& operator=(const TSharedRef& Other);
	T* operator->() const;
	T& Get() const;
};

template <class T>
class TSharedPtr
{
public:
	TSharedPtr();
	TSharedPtr(std::nullptr_t);
	TSharedPtr(const TSharedPtr& Other);
	TSharedPtr& operator=(const TSharedPtr& Other);
	TSharedPtr(const TSharedRef<T>& Ref);
	bool IsValid() const;
	T* Get() const;
	T* operator->() const;
	T& operator*() const;
	void Reset();
};
