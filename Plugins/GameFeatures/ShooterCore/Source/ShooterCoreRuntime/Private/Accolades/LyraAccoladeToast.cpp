#include "Accolades/LyraAccoladeToast.h"
#include "Accolades/LyraAccoladeHostWidget.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAccoladeToast)

void ULyraAccoladeToast::Present(const FPendingAccoladeEntry& Entry)
{
	Age = 0;
	Duration = Entry.Row.DisplayDuration;
	if (auto* Text = Cast<UTextBlock>(GetWidgetFromName(TEXT("AccoladeName")))) Text->SetText(Entry.Row.DisplayName);
	if (auto* Icon = Cast<UImage>(GetWidgetFromName(TEXT("AccoladeIcon"))))
	{
		if (auto* Texture = Cast<UTexture2D>(Entry.Icon)) Icon->SetBrushFromTexture(Texture);
		else if (auto* Material = Cast<UMaterialInterface>(Entry.Icon)) Icon->SetBrushFromMaterial(Material);
		else Icon->SetVisibility(ESlateVisibility::Collapsed);
	}
	SetRenderOpacity(0);
	if (Entry.Sound)
	{
		PlayingSound = UGameplayStatics::SpawnSound2D(this, Entry.Sound);
		UE_LOG(LogTemp, Display, TEXT("Accolade sound=%s audio_component=%s playing=%d"), *GetNameSafe(Entry.Sound), *GetNameSafe(PlayingSound), PlayingSound && PlayingSound->IsPlaying());
	}
}

void ULyraAccoladeToast::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
	Super::NativeTick(Geometry, DeltaSeconds);
	Age += DeltaSeconds;
	const float Alpha = FMath::Clamp(FMath::Min(Age / 0.18f, (Duration - Age) / 0.3f), 0.0f, 1.0f);
	SetRenderOpacity(Alpha);
	SetRenderTranslation(FVector2D(0, -16 * (1 - Alpha)));
}

void ULyraAccoladeToast::NativeDestruct()
{
	if (PlayingSound) PlayingSound->Stop();
	PlayingSound = nullptr;
	Super::NativeDestruct();
}
