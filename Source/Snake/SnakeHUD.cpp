#include "SnakeHUD.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "SnakePawn.h"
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
	DrawText(TEXT("a very short animal with a very large mouth"), FLinearColor(0.55f, 0.65f, 0.50f),
		38.f, 74.f, Small, 0.9f);

	DrawText(TEXT("W A S D  move        MOUSE  look        LMB  bite        E  slip away"),
		FLinearColor(0.80f, 0.82f, 0.76f), 36.f, H - 52.f, Small, 1.0f);

	const FLinearColor Reticle(0.70f, 1.0f, 0.35f, 0.9f);
	DrawLine(W * 0.5f - 13.f, H * 0.5f, W * 0.5f + 13.f, H * 0.5f, Reticle, 1.4f);
	DrawLine(W * 0.5f, H * 0.5f - 13.f, W * 0.5f, H * 0.5f + 13.f, Reticle, 1.4f);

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
