// Copyright Epic Games, Inc. All Rights Reserved.

#include "Feedback/ContextEffects/LyraContextEffectsLibrary.h"

#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraContextEffectsLibrary)

void ULyraContextEffectsLibrary::GetEffects(const FGameplayTag Effect, const FGameplayTagContainer Context,
	TArray<USoundBase*>& Sounds, TArray<UNiagaraSystem*>& NiagaraSystems)
{
	Sounds.Reset();
	NiagaraSystems.Reset();

	if (EffectsLoadState != EContextEffectsLibraryLoadState::Loaded)
	{
		LoadEffects();
	}

	for (const ULyraActiveContextEffects* ActiveEffect : ActiveContextEffects)
	{
		if (!IsValid(ActiveEffect) || !ActiveEffect->EffectTag.MatchesTagExact(Effect))
		{
			continue;
		}

		// An empty entry is deliberately the fallback for an empty request only.  Non-empty
		// entries match when every required tag is present exactly in the request.
		const bool bContextMatches = ActiveEffect->Context.IsEmpty()
			? Context.IsEmpty()
			: Context.HasAllExact(ActiveEffect->Context);
		if (!bContextMatches)
		{
			continue;
		}

		Sounds.Append(ActiveEffect->Sounds);
		NiagaraSystems.Append(ActiveEffect->NiagaraSystems);
	}
}

void ULyraContextEffectsLibrary::LoadEffects()
{
	if (EffectsLoadState == EContextEffectsLibraryLoadState::Loading)
	{
		return;
	}

	LoadEffectsInternal();
}

EContextEffectsLibraryLoadState ULyraContextEffectsLibrary::GetContextEffectsLibraryLoadState()
{
	return EffectsLoadState;
}

void ULyraContextEffectsLibrary::LoadEffectsInternal()
{
	EffectsLoadState = EContextEffectsLibraryLoadState::Loading;
	ActiveContextEffects.Reset();

	TArray<ULyraActiveContextEffects*> LoadedEffects;
	LoadedEffects.Reserve(ContextEffects.Num());
	for (const FLyraContextEffects& Entry : ContextEffects)
	{
		ULyraActiveContextEffects* Active = NewObject<ULyraActiveContextEffects>(this);
		Active->EffectTag = Entry.EffectTag;
		Active->Context = Entry.Context;

		for (const FSoftObjectPath& EffectPath : Entry.Effects)
		{
			UObject* LoadedObject = EffectPath.TryLoad();
			if (USoundBase* Sound = Cast<USoundBase>(LoadedObject))
			{
				Active->Sounds.Add(Sound);
			}
			else if (UNiagaraSystem* NiagaraSystem = Cast<UNiagaraSystem>(LoadedObject))
			{
				Active->NiagaraSystems.Add(NiagaraSystem);
			}
		}

		LoadedEffects.Add(Active);
	}

	LyraContextEffectLibraryLoadingComplete(MoveTemp(LoadedEffects));
}

void ULyraContextEffectsLibrary::LyraContextEffectLibraryLoadingComplete(TArray<ULyraActiveContextEffects*> LyraActiveContextEffects)
{
	ActiveContextEffects.Reset();
	ActiveContextEffects.Append(LyraActiveContextEffects);
	EffectsLoadState = EContextEffectsLibraryLoadState::Loaded;
}
