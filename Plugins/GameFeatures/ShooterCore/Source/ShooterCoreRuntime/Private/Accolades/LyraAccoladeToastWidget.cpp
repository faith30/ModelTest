// Copyright Epic Games, Inc. All Rights Reserved.

#include "Accolades/LyraAccoladeToastWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(LyraAccoladeToastWidget)

void ULyraAccoladeToastWidget::Present(const FText& DisplayName, UObject* IconObject, float Duration)
{
	Elapsed = 0.0f;
	TotalDuration = FMath::Max(Duration, 0.1f);
	SetRenderOpacity(0.0f);
	SetRenderTranslation(FVector2D(0.0f, -18.0f));
	if (AccoladeText)
	{
		AccoladeText->SetText(DisplayName);
	}
	if (AccoladeIcon)
	{
		FSlateBrush Brush = AccoladeIcon->GetBrush();
		Brush.SetResourceObject(IconObject);
		AccoladeIcon->SetBrush(Brush);
		AccoladeIcon->SetVisibility(IconObject ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void ULyraAccoladeToastWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Elapsed += InDeltaTime;
	const float IntroAlpha = FMath::Clamp(Elapsed / 0.18f, 0.0f, 1.0f);
	const float OutroAlpha = FMath::Clamp((TotalDuration - Elapsed) / 0.25f, 0.0f, 1.0f);
	const float Alpha = FMath::Min(IntroAlpha, OutroAlpha);
	SetRenderOpacity(Alpha);
	SetRenderTranslation(FVector2D(0.0f, FMath::Lerp(-18.0f, 0.0f, IntroAlpha)));
}
