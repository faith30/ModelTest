#pragma once
#include "Blueprint/UserWidget.h"
#include "LyraAccoladeToast.generated.h"

UCLASS(Blueprintable)
class ULyraAccoladeToast : public UUserWidget
{
	GENERATED_BODY()
public:
	void Present(const struct FPendingAccoladeEntry& Entry);
	virtual void NativeTick(const FGeometry& Geometry, float DeltaSeconds) override;
	virtual void NativeDestruct() override;
private:
	float Age = 0;
	float Duration = 2.5f;
	UPROPERTY(Transient) TObjectPtr<class UAudioComponent> PlayingSound;
};
