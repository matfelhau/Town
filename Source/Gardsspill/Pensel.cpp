#include "Pensel.h"

#include "Async/ParallelFor.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "Rendering/DrawElements.h"

namespace
{
constexpr int32 Arkskala = 3, FOLKEPLASS = 640; // rader nederst på arket til folk som settes sammen underveis

UTexture2D* LesBilde(const TCHAR* Navn, FSlateBrush& Pensel, int32 Ganger, int32 Ekstra = 0)
{
	// Hver piksel blir til Ganger x Ganger og jevnes ut først når den vises. Da er pikslene like store i alle størrelser
	FImage B; UTexture2D* T = nullptr;
	if (FImageUtils::LoadImage(*(FPaths::ProjectContentDir() / TEXT("Bilder") / Navn), B))
	{
		B.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB); const TArrayView64<FColor> F = B.AsBGRA8(); const int32 X = B.SizeX, Y = B.SizeY; TArray<FColor> K(F.GetData(), X * Y);
		// gjennomsiktige piksler låner farge av naboen, så kantene ikke får en mørk rand
		for (int32 J = 1; J < Y - 1; ++J) for (int32 I = 1; I < X - 1; ++I) if (F[J * X + I].A == 0) for (const int32 N : {-1, 1, -X, X}) if (const FColor& Q = F[J * X + I + N]; Q.A) { K[J * X + I] = FColor(Q.R, Q.G, Q.B, 0); break; }
		T = UTexture2D::CreateTransient(X * Ganger, (Y + Ekstra) * Ganger, PF_B8G8R8A8);
		if (T) { FTexture2DMipMap& M = T->GetPlatformData()->Mips[0]; FColor* Ut = static_cast<FColor*>(M.BulkData.Lock(LOCK_READ_WRITE)); ParallelFor(Y * Ganger, [&](int32 J) { for (int32 I = 0; I < X * Ganger; ++I) Ut[static_cast<int64>(J) * X * Ganger + I] = K[J / Ganger * X + I / Ganger]; }); FMemory::Memzero(Ut + static_cast<int64>(Y) * Ganger * X * Ganger, static_cast<int64>(Ekstra) * Ganger * X * Ganger * sizeof(FColor)); M.BulkData.Unlock(); T->SRGB = true; }
	}
	if (!T) { UE_LOG(LogTemp, Error, TEXT("MANGLER BILDE %s"), Navn); return nullptr; }
	T->Filter = TF_Bilinear; T->AddressX = T->AddressY = TA_Clamp; T->UpdateResource();
	Pensel.SetResourceObject(T); Pensel.DrawAs = ESlateBrushDrawType::Image; Pensel.ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
	return T;
}
}

bool UPensel::Start()
{
	Arkbilde = LesBilde(TEXT("ark.png"), Ark, Arkskala, FOLKEPLASS); if (Arkbilde) { Arkmaal = FVector2f(Arkbilde->GetSizeX(), Arkbilde->GetSizeY()) / Arkskala; Arkbunn = Arkbilde->GetSizeY() / Arkskala - FOLKEPLASS; } Bakkebilde = LesBilde(TEXT("bakke.png"), Grunn, 2);
	TArray<FString> Linjer; FFileHelper::LoadFileToStringArray(Linjer, *(FPaths::ProjectContentDir() / TEXT("Bilder/ark.txt")));
	for (const FString& L : Linjer)
	{
		TArray<FString> D; L.ParseIntoArray(D, TEXT(" ")); if (D.Num() != 7) continue;
		const auto Tall = [&D](int32 I) { return FCString::Atof(*D[I]); };
		const FFigur F{FVector2f(Tall(1), Tall(2)), FVector2f(Tall(3), Tall(4)), FVector2f(Tall(5), Tall(6))};
		if (D[0].StartsWith(TEXT("#"))) Bokstaver[FMath::Clamp(FCString::Atoi(*D[0].Mid(1)), 0, 255)] = F;
		else { Figurer.Add(D[0], F); if (D[0].EndsWith(TEXT("_v"))) Vinterfigurer.Add(D[0].LeftChop(2), F); }
	}
	return Arkbilde && Bakkebilde && Figurer.Num() > 50;
}

void UPensel::LastOpp(FIntPoint Hjorne, FIntPoint Storrelse, const TArray<FColor>& Bilde) const
{
	const int32 B = Storrelse.X * Arkskala, H = Storrelse.Y * Arkskala; FColor* Ut = static_cast<FColor*>(FMemory::Malloc(static_cast<SIZE_T>(B) * H * sizeof(FColor)));
	for (int32 J = 0; J < H; ++J) for (int32 I = 0; I < B; ++I) Ut[J * B + I] = Bilde[J / Arkskala * Storrelse.X + I / Arkskala];
	// skjermkortet henter bildet senere, så det ryddes først når det er brukt
	Arkbilde->UpdateTextureRegions(0, 1, new FUpdateTextureRegion2D(Hjorne.X * Arkskala, Hjorne.Y * Arkskala, 0, 0, B, H), B * sizeof(FColor), sizeof(FColor), reinterpret_cast<uint8*>(Ut), [](uint8* Data, const FUpdateTextureRegion2D* Del) { FMemory::Free(Data); delete Del; });
}

const FFigur& UPensel::Finn(const FString& Navn) const
{
	if (const FFigur* F = Figurer.Find(Navn)) return *F;
	if (const FFigur* F = SettSammen(Navn)) return *F;
	static TSet<FString> Meldt; if (!Meldt.Contains(Navn)) { Meldt.Add(Navn); UE_LOG(LogTemp, Error, TEXT("MANGLER FIGUR %s"), *Navn); }
	static const FFigur Tom{FVector2f(0, 0), FVector2f(1, 1), FVector2f(0, 0)}; return Tom;
}

void UPensel::Ny(const FGeometry& Plass)
{
	++Runde; Oppe.Punkter.Reset(); Oppe.Tall.Reset(); Nede.Punkter.Reset(); Nede.Tall.Reset();
	Vindu = FVector2D(Plass.GetLocalSize()); Flytting = Plass.GetAccumulatedRenderTransform();
}

void UPensel::Kvad(FBunke& B, const FVector2f (&P)[4], const FVector2f (&U)[4], const FColor (&C)[4])
{
	const SlateIndex N = B.Punkter.Num();
	for (int32 I = 0; I < 4; ++I) B.Punkter.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Flytting, P[I], U[I], FVector2f(1.0f, 1.0f), C[I]));
	B.Tall.Append({N, N + 1, N + 2, N, N + 2, N + 3});
}

void UPensel::Bakke(FVector2D Hjorne, FVector2D Storrelse, TFunctionRef<FLinearColor(double, double)> Lys, bool bDekke)
{
	// et rutenett, så hver rute kan ha sitt eget lys
	const FVector2D Halv = Vindu * 0.5 / Skala; constexpr double R = 32.0; const FFigur& Hvit = Finn(TEXT("hvit")); const FVector2f M = (Hvit.Hjorne + Hvit.Storrelse * 0.5f) / Arkmaal;
	const int32 Nx = FMath::RoundToInt(Storrelse.X / R), Ny = FMath::RoundToInt(Storrelse.Y / R);
	const int32 X0 = FMath::Clamp(FMath::FloorToInt((Midt.X - Halv.X - Hjorne.X) / R), 0, Nx), X1 = FMath::Clamp(FMath::CeilToInt((Midt.X + Halv.X - Hjorne.X) / R), 0, Nx);
	const int32 Y0 = FMath::Clamp(FMath::FloorToInt((Midt.Y - Halv.Y - Hjorne.Y) / R), 0, Ny), Y1 = FMath::Clamp(FMath::CeilToInt((Midt.Y + Halv.Y - Hjorne.Y) / R), 0, Ny);
	for (int32 Y = Y0; Y < Y1; ++Y) for (int32 X = X0; X < X1; ++X)
	{
		FVector2f P[4], U[4]; FColor C[4];
		for (int32 I = 0; I < 4; ++I)
		{
			const int32 A = X + (I == 1 || I == 2), B = Y + (I > 1); const FVector2D V = Hjorne + FVector2D(A, B) * R;
			P[I] = Pa(V); U[I] = bDekke ? M : FVector2f(static_cast<float>(A) / Nx, static_cast<float>(B) / Ny); C[I] = Lys(V.X, V.Y).GetClamped().ToFColor(false);
		}
		Kvad(bDekke ? Oppe : Nede, P, U, C);
	}
}

void UPensel::Figur(const FFigur& F, FVector2D Sted, const FStil& S)
{
	const double B = F.Storrelse.X * S.Skala.X, H = F.Storrelse.Y * S.Skala.Y, Fx = (S.bSpeil ? F.Storrelse.X - F.Fot.X : F.Fot.X) * S.Skala.X, Fy = F.Fot.Y * S.Skala.Y;
	const FVector2f M = Pa(Sted); const float Rom = static_cast<float>((B + H) * Skala);
	if (M.X < -Rom || M.Y < -Rom || M.X > Vindu.X + Rom || M.Y > Vindu.Y + Rom || S.Tone.A <= 0.003f) return;
	double Si, Co; FMath::SinCos(&Si, &Co, FMath::DegreesToRadians(S.Vinkel));
	FVector2f P[4], U[4]; const FColor K = S.Tone.GetClamped().ToFColor(false); const FColor C[4] = {K, K, K, K};
	for (int32 I = 0; I < 4; ++I)
	{
		const bool bHoyre = I == 1 || I == 2; const float V = I > 1 ? S.Bunn : S.Topp;
		const double X = (bHoyre ? B : 0.0) - Fx + S.Svai * (1.0 - V), Y = V * H - Fy;
		P[I] = Pa(Sted + FVector2D(X * Co - Y * Si, X * Si + Y * Co));
		U[I] = (F.Hjorne + FVector2f((bHoyre != S.bSpeil ? 1.0f : 0.0f) * F.Storrelse.X, V * F.Storrelse.Y)) / Arkmaal;
	}
	Kvad(Oppe, P, U, C);
}

void UPensel::Flate(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone)
{
	static const FString Hvit(TEXT("hvit")); const FFigur& F = Finn(Hvit); const FVector2f M = (F.Hjorne + F.Storrelse * 0.5f) / Arkmaal;
	const FVector2f P[4] = {Pa(Hjorne), Pa(Hjorne + FVector2D(Storrelse.X, 0.0)), Pa(Hjorne + Storrelse), Pa(Hjorne + FVector2D(0.0, Storrelse.Y))}, U[4] = {M, M, M, M};
	const FColor K = Tone.GetClamped().ToFColor(false); const FColor C[4] = {K, K, K, K}; Kvad(Oppe, P, U, C);
}

void UPensel::Panel(FVector2D H, FVector2D S, const FLinearColor& Tone, double Lofting)
{
	// ni deler av en avrundet flate, med skygge under
	const FFigur& F = Finn(TEXT("panel")); constexpr float K = 8.0f;
	const auto Tegn = [&](FVector2D O, const FLinearColor& T)
	{
		const double X[4] = {0.0, K, S.X - K, S.X}, Y[4] = {0.0, K, S.Y - K, S.Y}; const float Q[4] = {0.0f, K, F.Storrelse.X - K, F.Storrelse.X};
		const FColor Fa = T.GetClamped().ToFColor(false); const FColor C[4] = {Fa, Fa, Fa, Fa};
		for (int32 J = 0; J < 3; ++J) for (int32 I = 0; I < 3; ++I)
		{
			FVector2f P[4], U[4]; for (int32 N = 0; N < 4; ++N) { const int32 A = I + (N == 1 || N == 2), B = J + (N > 1); P[N] = Pa(O + FVector2D(X[A], Y[B])); U[N] = (F.Hjorne + FVector2f(Q[A], Q[B])) / Arkmaal; }
			Kvad(Oppe, P, U, C);
		}
	};
	if (Lofting > 0.0) Tegn(H + FVector2D(0.0, Lofting), FLinearColor(0.02f, 0.02f, 0.06f, 0.55f * Tone.A));
	Tegn(H, Tone);
}

double UPensel::Bredde(const FString& Ord, double Storrelse) const
{
	double B = 0.0; for (const TCHAR C : Ord) B += (C == ' ' ? 3.0 : Bokstaver[C < 256 ? C : '?'].Storrelse.X) + 1.0;
	return FMath::Max(0.0, B - 1.0) * Storrelse;
}

void UPensel::Tekst(const FString& Ord, FVector2D Sted, const FLinearColor& Tone, double Str, double Justering, bool bSkygge)
{
	for (int32 Runde = bSkygge ? 0 : 1; Runde < 2; ++Runde)
	{
		double X = FMath::RoundToDouble(Sted.X - Bredde(Ord, Str) * Justering); FStil S; S.Skala = FVector2D(Str, Str); S.Tone = Runde ? Tone : FLinearColor(0.02f, 0.02f, 0.06f, 0.6f * Tone.A);
		for (const TCHAR C : Ord)
		{
			if (C == ' ') { X += 4.0 * Str; continue; }
			const FFigur& F = Bokstaver[C < 256 ? C : '?']; Figur(F, FVector2D(X, Sted.Y + (Runde ? 0.0 : Str)), S); X += (F.Storrelse.X + 1.0) * Str;
		}
	}
}

void UPensel::Send(FSlateWindowElementList& Ut, const FGeometry& Plass, int32& Lag)
{
	const auto Legg = [&](FBunke& B, const FSlateBrush& P)
	{
		if (B.Tall.IsEmpty()) return;
		FSlateDrawElement::MakeCustomVerts(Ut, ++Lag, FSlateApplication::Get().GetRenderer()->GetResourceHandle(P), B.Punkter, B.Tall, nullptr, 0, 0);
	};
	Legg(Nede, Grunn); Legg(Oppe, Ark);
}
