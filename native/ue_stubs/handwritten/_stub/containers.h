// _stub/containers.h - TArray, TArrayView, TMap, TSet, TPair (handwritten; members limited to the
// facts entries TArray, TMap, TSet, TPair in docs/ue_api_facts.json). Declarations only, except TArray
// (trivial bodies, see there).
#pragma once

#include "_stub/base.h"

enum class EAllowShrinking : uint8;   // opaque: only used through default arguments

template <class KeyType, class ValueType>
struct TPair
{
	KeyType Key;
	ValueType Value;
};

// TArray. Its members are DEFINED here, with trivial bodies (nothing is ever run), not only declared: the
// engine defines TArray in its header too, and a declaration-only member cannot be used with an element type
// of internal linkage. PC round 11 compiled exactly that (SunturnSkelTest.cpp:96: TArray<FShot> Shots; with
// FShot in an unnamed namespace, then Add / Reset / Num / operator[]); against declarations clang ends the
// translation unit with "has internal linkage but is not defined" and "used but not defined in this
// translation unit, and cannot be defined in any other translation unit because its type does not have
// linkage". The signatures are the facts' and nothing else: a body adds no accepted form.
// TMap / TSet below are still declarations only (no real build has used them with such a type).
template <class T>
class TArray
{
public:
	using ElementType = T;
	using SizeType = int32;

	TArray() {}
	TArray(const TArray& Other) {}
	TArray(TArray&& Other) {}
	TArray& operator=(const TArray& Other) { return *this; }
	TArray& operator=(TArray&& Other) { return *this; }
	~TArray() {}
	// PC round 11 (VERIFIED call form, SunturnDirector.cpp:397): TArray<FString>{ CaptureName }. The braced
	// list needs this constructor; assignment from a braced list is not in the facts and is not declared.
	TArray(std::initializer_list<ElementType> InitList) {}

	int32 Num() const { return StubNum; }
	SizeType Add(const ElementType& Item) { return StubNum; }
	SizeType Add(ElementType&& Item) { return StubNum; }
	// PC round 9 (KNOWN, SunturnProbeKf1.cpp:332): the lvalue form compiled with its result discarded; the
	// return type is from memory (see the facts). No rvalue overload.
	SizeType AddUnique(const ElementType& Item) { return StubNum; }
	template <class... ArgsType>
	SizeType Emplace(ArgsType&&... Args) { return StubNum; }
	void Reserve(SizeType Number) {}
	void Reset(SizeType NewSize = 0) {}
	void Empty(SizeType Slack = 0) {}
	void SetNum(SizeType NewNum, EAllowShrinking AllowShrinking = stub_def<EAllowShrinking>()) {}
	// PC round 11 (VERIFIED call form, SunturnSkelTest.cpp:197): Number copies of Element.
	void Init(const ElementType& Element, SizeType Number) {}
	bool IsValidIndex(SizeType Index) const { return Index >= 0 && Index < StubNum; }
	ElementType& operator[](SizeType Index) { return StubData[Index]; }
	const ElementType& operator[](SizeType Index) const { return StubData[Index]; }
	ElementType* GetData() { return StubData; }
	const ElementType* GetData() const { return StubData; }
	bool Contains(const ElementType& Item) const { return false; }
	ElementType* begin() { return StubData; }
	ElementType* end() { return StubData; }
	const ElementType* begin() const { return StubData; }
	const ElementType* end() const { return StubData; }

private:
	// Only so that the bodies above have something to return (stub use only; never read by shell code).
	ElementType* StubData = nullptr;
	SizeType StubNum = 0;
};

// TArrayView<const uint8> is only used as FFileHelper::SaveArrayToFile's parameter type.
template <class T>
class TArrayView
{
public:
	TArrayView(const TArray<std::remove_const_t<T>>& Array);
};

template <class K, class V>
class TMap
{
public:
	using KeyType = K;
	using ValueType = V;
	using ElementType = TPair<K, V>;

	TMap();
	TMap(const TMap& Other);
	TMap(TMap&& Other);
	TMap& operator=(const TMap& Other);
	TMap& operator=(TMap&& Other);
	~TMap();

	ValueType& Add(const KeyType& InKey, const ValueType& InValue);
	ValueType* Find(const KeyType& Key);
	const ValueType* Find(const KeyType& Key) const;
	bool Contains(const KeyType& Key) const;
	int32 Remove(const KeyType& InKey);
	int32 Num() const;
	void Empty(int32 ExpectedNumElements = 0);
	ElementType* begin();
	ElementType* end();
	const ElementType* begin() const;
	const ElementType* end() const;
};

struct FSetElementId
{
};

template <class T>
class TSet
{
public:
	using ElementType = T;
	using KeyType = T;

	TSet();
	TSet(const TSet& Other);
	TSet& operator=(const TSet& Other);
	~TSet();

	FSetElementId Add(const ElementType& InElement);
	bool Contains(const KeyType& Key) const;
	void Empty(int32 ExpectedNumElements = 0);
	int32 Num() const;
};
