// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Blueprint/UserWidget.h"

#include "LyraAccoladeToastWidget.generated.h"

class UImage;
class UTextBlock;

/** Presentation-only toast. Its Widget Blueprint supplies the designer-authored layout. */
UCLASS(BlueprintType)
class ULyraAccoladeToastWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Present(const FText& DisplayName, UObject* IconObject, float Duration);

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> AccoladeText;

	UPROPERTY(BlueprintReadOnly, meta=(BindWidgetOptional))
	TObjectPtr<UImage> AccoladeIcon;

private:
	float Elapsed = 0.0f;
	float TotalDuration = 1.0f;
};
