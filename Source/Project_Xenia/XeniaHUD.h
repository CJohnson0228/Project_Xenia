// Project Xenia - canvas HUD for the demo (objective, dialogue lines, health, ammo, crosshair, prompts)

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "XeniaHUD.generated.h"

UCLASS()
class AXeniaHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

protected:
	void DrawBar(float X, float Y, float W, float H, float Fraction, const FLinearColor& Fill);
	void DrawShadowText(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale = 1.0f);
};
