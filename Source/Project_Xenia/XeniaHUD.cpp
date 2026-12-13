// Project Xenia - canvas HUD for the demo

#include "XeniaHUD.h"
#include "XeniaMissionDirector.h"
#include "XeniaHealthComponent.h"
#include "XeniaWorldActors.h"
#include "Project_XeniaCharacter.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"

void AXeniaHUD::DrawShadowText(const FString& Text, float X, float Y, const FLinearColor& Color, UFont* Font, float Scale)
{
	DrawText(Text, FLinearColor(0, 0, 0, 0.8f), X + 2, Y + 2, Font, Scale);
	DrawText(Text, Color, X, Y, Font, Scale);
}

void AXeniaHUD::DrawBar(float X, float Y, float W, float H, float Fraction, const FLinearColor& Fill)
{
	DrawRect(FLinearColor(0, 0, 0, 0.55f), X - 2, Y - 2, W + 4, H + 4);
	DrawRect(Fill, X, Y, W * FMath::Clamp(Fraction, 0.0f, 1.0f), H);
}

void AXeniaHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas) return;

	const float SX = Canvas->ClipX, SY = Canvas->ClipY;
	// engine fonts are tiny; scale the whole HUD up (1.7x at 1080p)
	const float UI = 1.7f * FMath::Max(0.75f, SY / 1080.0f);
	UFont* Small = GEngine->GetSmallFont();
	UFont* Medium = GEngine->GetMediumFont();
	UFont* Large = GEngine->GetLargeFont();
	const FLinearColor Teal(0.45f, 0.95f, 1.0f), White(0.95f, 0.95f, 0.95f), Amber(1.0f, 0.75f, 0.25f);

	AXeniaMissionDirector* Director = AXeniaMissionDirector::Get(this);
	AProject_XeniaCharacter* Player = Cast<AProject_XeniaCharacter>(GetOwningPawn());

	// ---- ending screen
	if (Director && Director->bEnded)
	{
		DrawRect(FLinearColor(0.0f, 0.02f, 0.04f, 0.85f), 0, 0, SX, SY);
		DrawShadowText(Director->EndTitle, SX * 0.18f, SY * 0.36f, Teal, Large, 1.6f * UI);
		TArray<FString> BodyLines;
		Director->EndBody.ParseIntoArrayLines(BodyLines);
		float Y = SY * 0.36f + 45 * UI;
		for (const FString& L : BodyLines) { DrawShadowText(L, SX * 0.18f, Y, White, Medium, 1.2f * UI); Y += 22 * UI; }
		DrawShadowText(TEXT("End of the Lvl_Intro test walkthrough."), SX * 0.18f, Y + 25 * UI, Amber, Medium, 1.0f * UI);
		return;
	}

	// ---- objective + dialogue lines
	if (Director)
	{
		if (!Director->Objective.IsEmpty())
		{
			DrawShadowText(TEXT("OBJECTIVE"), 24 * UI, 30 * UI, Teal, Small, 1.2f * UI);
			DrawShadowText(Director->Objective, 24 * UI, 48 * UI, White, Medium, 1.0f * UI);
		}
		float Y = 84 * UI;
		for (const AXeniaMissionDirector::FLine& L : Director->Lines)
		{
			DrawShadowText(L.Text, 24 * UI, Y, FLinearColor(0.85f, 0.9f, 0.95f), Medium, 0.9f * UI);
			Y += 18 * UI;
		}
	}

	if (!Player) return;

	// ---- health
	if (UXeniaHealthComponent* H = Player->GetHealthComponent())
	{
		const float F = H->GetFraction();
		DrawShadowText(TEXT("HEALTH"), 24 * UI, SY - 52 * UI, Teal, Small, 1.1f * UI);
		DrawBar(24 * UI, SY - 38 * UI, 200 * UI, 9 * UI, F, F > 0.35f ? FLinearColor(0.4f, 0.9f, 1.0f) : FLinearColor(1.0f, 0.25f, 0.2f));
		if (F < 0.35f && !H->IsDead())
		{
			DrawRect(FLinearColor(0.6f, 0.0f, 0.0f, 0.25f * (1.0f - F / 0.35f)), 0, 0, SX, SY);
		}
	}

	// ---- weapon
	if (Player->HasWeapon())
	{
		const FString Ammo = Player->IsReloading() ? TEXT("RELOADING") : FString::Printf(TEXT("%d / %d"), Player->GetAmmo(), Player->GetMagazineSize());
		DrawShadowText(TEXT("INVADER RIFLE"), SX - 170 * UI, SY - 52 * UI, Teal, Small, 1.1f * UI);
		DrawShadowText(Ammo, SX - 170 * UI, SY - 40 * UI, White, Large, 1.3f * UI);

		if (Player->IsWeaponDrawn())
		{
			const float CX = SX * 0.5f, CY = SY * 0.5f, G = 4 * UI, L = 7 * UI;
			const FLinearColor C = Player->GetHitMarkerAlpha() > 0.0f ? FLinearColor(1.0f, 0.3f, 0.25f) : White;
			DrawLine(CX - G - L, CY, CX - G, CY, C, 2);
			DrawLine(CX + G, CY, CX + G + L, CY, C, 2);
			DrawLine(CX, CY - G - L, CX, CY - G, C, 2);
			DrawLine(CX, CY + G, CX, CY + G + L, C, 2);
		}
	}

	// ---- interaction prompt
	if (AXeniaInteractable* I = Player->GetFocusInteractable())
	{
		const FString P = FString::Printf(TEXT("Hold E: %s"), *I->Prompt);
		float TW, TH;
		GetTextSize(P, TW, TH, Medium, 1.1f * UI);
		DrawShadowText(P, (SX - TW) * 0.5f, SY * 0.68f, Amber, Medium, 1.1f * UI);
		if (Player->GetInteractProgress() > 0.0f)
		{
			DrawBar((SX - 160 * UI) * 0.5f, SY * 0.68f + 22 * UI, 160 * UI, 6 * UI, Player->GetInteractProgress(), Amber);
		}
	}
}
