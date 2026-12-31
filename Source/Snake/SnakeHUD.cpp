#include "SnakeHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "SnakePawn.h"
#include "Victim.h"
#include "SnakeWorld.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ASnakeHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas)
	{
		return;
	}

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	ASnakePawn* Snake = Cast<ASnakePawn>(GetOwningPawn());
	ASnakeWorld* World = nullptr;
	TActorIterator<ASnakeWorld> WorldIt(GetWorld());
	if (WorldIt)
	{
		World = *WorldIt;
	}

	UFont* Big = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* Small = GEngine ? GEngine->GetMediumFont() : nullptr;

	static const bool bNoSplit = FParse::Param(FCommandLine::Get(), TEXT("SnakeNoSplit"));
	AVictim* Target = World && Snake && Snake->BiteReady() ? World->FindBiteTarget(Snake->GetActorLocation(), Snake->BiteAim()) : nullptr;
	const FLinearColor Ink = Target ? FLinearColor(1.f,.24f,.008f) : FLinearColor(.55f,1.f,.27f);
	auto Crosshair = [&](float X, float Y)
	{
		for (float Sign : {-1.f,1.f})
		{
			for (float Weight : {5.f,2.5f})
			{
				const FLinearColor Color = Weight > 3 ? FLinearColor::Black : Ink;
				DrawLine(X+Sign*5,Y,X+Sign*17,Y,Color,Weight);
				DrawLine(X,Y+Sign*5,X,Y+Sign*17,Color,Weight);
			}
		}
		DrawRect(Ink,X-1.5f,Y-1.5f,3,3);
	};
	if (!bNoSplit && World && World->IsSplit() && Snake && Snake->GetSnakeRT() && World->GetRoomRT())
	{
		// The whole screen is ours: a black card, then the two eyes.
		DrawRect(FLinearColor(0.f, 0.f, 0.f, 1.f), 0.f, 0.f, W, H);

		DrawTexture(Snake->GetSnakeRT(), 0.f, 0.f, W * 0.5f, H, 0.f, 0.f, 1.f, 1.f,
			FLinearColor::White, BLEND_Opaque);
		DrawTexture(World->GetRoomRT(), W * 0.5f, 0.f, W * 0.5f, H, 0.f, 0.f, 1.f, 1.f,
			FLinearColor::White, BLEND_Opaque);

		DrawRect(FLinearColor(0.35f, 0.85f, 0.35f, 0.9f), W * 0.5f - 1.f, 0.f, 2.f, H);

		DrawText(TEXT("YOU"), FLinearColor(0.55f, 1.0f, 0.45f), 22.f, 16.f, Small, 1.15f);
		DrawText(TEXT("THE ROOM"), FLinearColor(1.0f, 0.55f, 0.40f), W * 0.5f + 22.f, 16.f, Small, 1.15f);
		DrawText(World->GetRoomTitle(), FLinearColor(0.85f, 0.85f, 0.75f), 22.f, 48.f, Small, 0.95f);

		const FString Objective = World->GetObjective();
		float OW = 0.f;
		float OH = 0.f;
		GetTextSize(Objective, OW, OH, Small, 1.0f);
		DrawText(Objective, FLinearColor(0.95f, 0.75f, 0.30f), W - OW - 24.f, 20.f, Small, 1.0f);

		FVector2D Aim(.5,.5);
		if (Target) Aim = Snake->StrikePoint(Target->BitePoint());
		if (!Snake->IsHolding()) Crosshair(W*.5f*Aim.X,H*Aim.Y);
		FString BiteHint = Target ? FString::Printf(TEXT("BITE NOW: %s   |   Left click or Left Ctrl"), *Target->GetVictimName())
			: FString(TEXT("Aim with mouse. Orange = bite!  Left click or Left Ctrl"));
		if (AVictim* Held = Snake->HeldPerson())
		{
			BiteHint = FString::Printf(TEXT("HOLDING ON: %s   |   Release in %.1f s"), *Held->GetVictimName(), Snake->HoldRemaining());
			DrawRect(FLinearColor::Black,14,H-49,W*.45f,7);
			DrawRect(FLinearColor(1,.25f,.01f),14,H-49,W*.045f*Snake->HoldRemaining(),7);
		}
		DrawText(FString::Printf(TEXT("BITES  %d"),Snake->GetBiteCount()), FLinearColor(1,.55f,.18f),22,72,Small,1.f);
		float HintWidth = 0.f, HintHeight = 0.f;
		GetTextSize(BiteHint, HintWidth, HintHeight, Small, 1.f);
		DrawRect(FLinearColor(0,0,0,.72f), 14.f, H-39.f, HintWidth+20.f, HintHeight+12.f);
		DrawText(BiteHint, Ink, 24.f, H-33.f, Small, 1.f);
		const FString Prompt = World->GetPrompt();
		if (!Prompt.IsEmpty())
		{
			float PW = 0.f;
			float PH = 0.f;
			GetTextSize(Prompt, PW, PH, Small, 1.25f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), (W - PW) * 0.5f - 18.f, H - 92.f, PW + 36.f, 46.f);
			DrawText(Prompt, FLinearColor(0.75f, 1.0f, 0.70f), (W - PW) * 0.5f, H - 82.f, Small, 1.25f);
		}

		if (Snake)
		{
			const FString Status = Snake->GetStatusMessage();
			if (!Status.IsEmpty())
			{
				float SW = 0.f;
				float SH = 0.f;
				GetTextSize(Status, SW, SH, Big, 1.3f);
				DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.65f), (W - SW) * 0.5f - 20.f, H - 172.f, SW + 40.f, SH + 16.f);
				DrawText(Status, FLinearColor(1.0f, 0.85f, 0.30f), (W - SW) * 0.5f, H - 164.f, Big, 1.3f);
			}
		}
		return;
	}

	DrawText(TEXT("SNAKE"), FLinearColor(0.62f, 0.95f, 0.30f), 36.f, 26.f, Big, 1.7f);
	DrawText(TEXT("beneath the building"), FLinearColor(0.55f, 0.65f, 0.50f),
		38.f, 74.f, Small, 0.9f);

	DrawText(TEXT("W A S D  move        MOUSE  look        Left click or Left Ctrl  bite        E  slip away"),
		FLinearColor(0.80f, 0.82f, 0.76f), 36.f, H - 52.f, Small, 1.0f);

	Crosshair(W*.5f,H*.5f);

	if (World)
	{
		const FString Objective = World->GetObjective();
		DrawText(Objective, FLinearColor(0.95f, 0.75f, 0.30f), 38.f, H - 86.f, Small, 1.0f);

		if (World->IsComplete())
		{
			float CW = 0.f;
			float CH = 0.f;
			GetTextSize(TEXT("THE BUILDING IS YOURS"), CW, CH, Big, 2.4f);
			DrawText(TEXT("THE BUILDING IS YOURS"), FLinearColor(0.55f, 1.0f, 0.35f),
				(W - CW) * 0.5f, H * 0.16f, Big, 2.4f);
		}
	}


	if (Snake)
	{
		const FString Status = Snake->GetStatusMessage();
		if (!Status.IsEmpty())
		{
			float TextW = 0.f;
			float TextH = 0.f;
			GetTextSize(Status, TextW, TextH, Big, 1.5f);
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.55f), (W - TextW) * 0.5f - 18.f, H - 150.f - 8.f, TextW + 36.f, TextH + 16.f);
			DrawText(Status, FLinearColor(1.0f, 0.82f, 0.25f), (W - TextW) * 0.5f, H - 150.f, Big, 1.5f);
		}

		const FString Bites = FString::Printf(TEXT("BITES  %d"), Snake->GetBiteCount());
		float BW = 0.f;
		float BH = 0.f;
		GetTextSize(Bites, BW, BH, Small, 1.1f);
		DrawText(Bites, FLinearColor(0.95f, 0.45f, 0.25f), W - BW - 40.f, 32.f, Small, 1.1f);
	}
}
