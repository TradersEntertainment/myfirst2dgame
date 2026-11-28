// _stub/containers.h - TArray, TArrayView, TMap, TSet, TPair (handwritten; members limited to the
// facts entries TArray, TMap, TSet, TPair in docs/ue_api_facts.json). Declarations only.
#pragma once

#include "_stub/base.h"

enum class EAllowShrinking : uint8;   // opaque: only used through default arguments

template <class KeyType, class ValueType>
struct TPair
{
	KeyType Key;
	ValueType Value;
};

template <class T>
class TArray
{
public:
	using ElementType = T;
	using SizeType = int32;

	TArray();
	TArray(const TArray& Other);
	TArray(TArray&& Other);
	TArray& operator=(const TArray& Other);
	TArray& operator=(TArray&& Other);
	~TArray();
	// PC round 11 (VERIFIED call form, SunturnDirector.cpp:397): TArray<FString>{ CaptureName }. The braced
	// list needs this constructor; assignment from a braced list is not in the facts and is not declared.
	TArray(std::initializer_list<ElementType> InitList);

	int32 Num() const;
	SizeType Add(const ElementType& Item);
	SizeType Add(ElementType&& Item);
	// PC round 9 (KNOWN, SunturnProbeKf1.cpp:332): the lvalue form compiled with its result discarded; the
	// return type is from memory (see the facts). No rvalue overload.
	SizeType AddUnique(const ElementType& Item);
	template <class... ArgsType>
	SizeType Emplace(ArgsType&&... Args);
	void Reserve(SizeType Number);
	void Reset(SizeType NewSize = 0);
	void Empty(SizeType Slack = 0);
	void SetNum(SizeType NewNum, EAllowShrinking AllowShrinking = stub_def<EAllowShrinking>());
	// PC round 11 (VERIFIED call form, SunturnSkelTest.cpp:197): Number copies of Element.
	void Init(const ElementType& Element, SizeType Number);
	bool IsValidIndex(SizeType Index) const;
	ElementType& operator[](SizeType Index);
	const ElementType& operator[](SizeType Index) const;
	ElementType* GetData();
	const ElementType* GetData() const;
	bool Contains(const ElementType& Item) const;
	ElementType* begin();
	ElementType* end();
	const ElementType* begin() const;
	const ElementType* end() const;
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
