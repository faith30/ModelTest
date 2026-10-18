// Copyright Epic Games, Inc. All Rights Reserved.


#include "LyraContextEffectsInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraContextEffectsInterface)

namespace LyraContextDispatch
{
	static thread_local TArray<TSet<const UObject*>> Scopes;
	void Begin() { Scopes.Emplace(); }
	void End() { Scopes.Pop(); }
	bool Visit(const UObject* Receiver)
	{
		if (Scopes.IsEmpty()) return true;
		if (Scopes.Last().Contains(Receiver)) return false;
		Scopes.Last().Add(Receiver);
		return true;
	}
}

