// Copyright Epic Games, Inc. All Rights Reserved.

#include "Feedback/ContextEffects/LyraContextEffectsLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraContextEffectsLibrary)

// Context effects runtime implementation.
void ULyraContextEffectsLibrary::GetEffects(const FGameplayTag Effect, const FGameplayTagContainer Context,
	TArray<USoundBase*>& Sounds, TArray<UNiagaraSystem*>& NiagaraSystems)
{
	Sounds.Reset();
	NiagaraSystems.Reset();
	if (EffectsLoadState != EContextEffectsLibraryLoadState::Loaded) return;
	for (const ULyraActiveContextEffects* Entry : ActiveContextEffects)
	{
		if (!Entry || Entry->EffectTag != Effect) continue;
		if (Entry->Context.IsEmpty() ? !Context.IsEmpty() : !Context.HasAllExact(Entry->Context)) continue;
		for (USoundBase* Sound : Entry->Sounds) Sounds.Add(Sound);
		for (UNiagaraSystem* System : Entry->NiagaraSystems) NiagaraSystems.Add(System);
	}
}

void ULyraContextEffectsLibrary::LoadEffects()
{
	if (EffectsLoadState == EContextEffectsLibraryLoadState::Loading) return;
	EffectsLoadState = EContextEffectsLibraryLoadState::Loading;
	ActiveContextEffects.Reset();
	LoadEffectsInternal();
}

EContextEffectsLibraryLoadState ULyraContextEffectsLibrary::GetContextEffectsLibraryLoadState()
{
	return EffectsLoadState;
}

void ULyraContextEffectsLibrary::LoadEffectsInternal()
{
	TArray<ULyraActiveContextEffects*> Loaded;
	for (const FLyraContextEffects& Entry : ContextEffects)
	{
		ULyraActiveContextEffects* Active = NewObject<ULyraActiveContextEffects>(this);
		Active->EffectTag = Entry.EffectTag;
		Active->Context = Entry.Context;
		for (const FSoftObjectPath& Path : Entry.Effects)
		{
			UObject* Asset = Path.TryLoad();
			if (USoundBase* Sound = Cast<USoundBase>(Asset)) Active->Sounds.Add(Sound);
			else if (UNiagaraSystem* System = Cast<UNiagaraSystem>(Asset)) Active->NiagaraSystems.Add(System);
		}
		Loaded.Add(Active);
	}
	LyraContextEffectLibraryLoadingComplete(MoveTemp(Loaded));
}

void ULyraContextEffectsLibrary::LyraContextEffectLibraryLoadingComplete(TArray<ULyraActiveContextEffects*> LyraActiveContextEffects)
{
	ActiveContextEffects.Reset();
	for (ULyraActiveContextEffects* Entry : LyraActiveContextEffects) ActiveContextEffects.Add(Entry);
	EffectsLoadState = EContextEffectsLibraryLoadState::Loaded;
}
