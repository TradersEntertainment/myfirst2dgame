// _stub/sharedptr.h - TSharedPtr / TSharedRef / MakeShared (handwritten; members limited to the facts
// entries TSharedPtr, TSharedRef and MakeShared in docs/ue_api_facts.json). Declarations only, except
// MakeShared, whose body checks the construction the way the engine's does (new T(Forward(Args)...)).
// ESPMode is not modelled (stricter: TSharedRef<T, Mode> does not compile here).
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
	// Facts: "template <typename OtherType> TSharedPtr(const TSharedRef<OtherType>& InSharedRef)" -
	// derived to base / adding const (TSharedRef<FStandaloneCompositeFont> -> TSharedPtr<const FCompositeFont>).
	template <class OtherType, class = std::enable_if_t<std::is_convertible_v<OtherType*, T*>>>
	TSharedPtr(const TSharedRef<OtherType>& InSharedRef);
	bool IsValid() const;
	T* Get() const;
	T* operator->() const;
	T& operator*() const;
	void Reset();
};

// Facts: MakeShared (Templates/SharedPointer.h, KNOWN; the call form compiled with UE 5.8.4). Not a
// catch-all: like the engine's, it is unconstrained and fails hard when InObjectType has no matching
// accessible constructor - the body below performs that construction (with the usual conversion warnings).
template <class InObjectType, class... InArgTypes>
TSharedRef<InObjectType> MakeShared(InArgTypes&&... Args)
{
	static_cast<void>(new InObjectType(std::forward<InArgTypes>(Args)...));
	return stub_def<TSharedRef<InObjectType>>();
}
