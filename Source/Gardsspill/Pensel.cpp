#include "Pensel.h"

#include "Async/ParallelFor.h"
#include "Sendbilde.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "Rendering/DrawElements.h"

namespace
{
constexpr int32 Arkskala = 3, FOLKEPLASS = 800; // rader nederst på arket til folk som settes sammen underveis. Hele arket ganger Arkskala må holde seg under 16384, som er det største skjermkortet tar

UTexture2D* LesFil(const FString& Navn, FSlateBrush& Pensel, int32 Ganger, int32 Ekstra = 0)
{
	// Hver piksel blir til Ganger x Ganger og jevnes ut først når den vises. Da er pikslene like store i alle størrelser
	FImage B; UTexture2D* T = nullptr;
	if (FImageUtils::LoadImage(*Navn, B))
	{
		B.ChangeFormat(ERawImageFormat::BGRA8, EGammaSpace::sRGB); const TArrayView64<FColor> F = B.AsBGRA8(); const int32 X = B.SizeX, Y = B.SizeY; TArray<FColor> K(F.GetData(), X * Y);
		// gjennomsiktige piksler låner farge av naboen, så kantene ikke får en mørk rand
		for (int32 J = 1; J < Y - 1; ++J) for (int32 I = 1; I < X - 1; ++I) if (F[J * X + I].A == 0) for (const int32 N : {-1, 1, -X, X}) if (const FColor& Q = F[J * X + I + N]; Q.A) { K[J * X + I] = FColor(Q.R, Q.G, Q.B, 0); break; }
		T = UTexture2D::CreateTransient(X * Ganger, (Y + Ekstra) * Ganger, PF_B8G8R8A8);
		if (T) { FTexture2DMipMap& M = T->GetPlatformData()->Mips[0]; FColor* Ut = static_cast<FColor*>(M.BulkData.Lock(LOCK_READ_WRITE)); ParallelFor(Y * Ganger, [&](int32 J) { for (int32 I = 0; I < X * Ganger; ++I) Ut[static_cast<int64>(J) * X * Ganger + I] = K[J / Ganger * X + I / Ganger]; }); FMemory::Memzero(Ut + static_cast<int64>(Y) * Ganger * X * Ganger, static_cast<int64>(Ekstra) * Ganger * X * Ganger * sizeof(FColor)); M.BulkData.Unlock(); T->SRGB = true; }
	}
	if (!T) { UE_LOG(LogTemp, Error, TEXT("MANGLER BILDE %s"), *Navn); return nullptr; }
	T->Filter = TF_Bilinear; T->AddressX = T->AddressY = TA_Clamp; SendBilde(T);
	Pensel.SetResourceObject(T); Pensel.DrawAs = ESlateBrushDrawType::Image; Pensel.ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY());
	return T;
}
UTexture2D* LesBilde(const TCHAR* Navn, FSlateBrush& Pensel, int32 Ganger, int32 Ekstra = 0) { return LesFil(FPaths::ProjectContentDir() / TEXT("Bilder") / Navn, Pensel, Ganger, Ekstra); }

// Linjene i ark.txt og folkeark.txt, se Verktoy/skog.js
void LesLinjer(const TCHAR* Fil, TFunctionRef<void(const FString&, const FFigur&)> Ny)
{
	TArray<FString> Linjer; FFileHelper::LoadFileToStringArray(Linjer, *(FPaths::ProjectContentDir() / TEXT("Bilder") / Fil));
	for (const FString& L : Linjer)
	{
		TArray<FString> D; L.ParseIntoArray(D, TEXT(" ")); if (D.Num() != 7 && D.Num() != 11) continue;
		const auto Tall = [&D](int32 I) { return FCString::Atof(*D[I]); };
		FFigur F{FVector2f(Tall(1), Tall(2)), FVector2f(Tall(3), Tall(4)), FVector2f(Tall(5), Tall(6))};
		if (D.Num() == 11) { const FVector2f Klipt(Tall(7), Tall(8)); F.Fra = F.Hjorne; F.Til = F.Hjorne + F.Storrelse; F.Hjorne = F.Hjorne - Klipt; F.Fot = F.Fot + Klipt; F.Storrelse = FVector2f(Tall(9), Tall(10)); }
		Ny(D[0], F);
	}
}
}

bool UPensel::FarPlass() const { return Arkbilde && FMath::Max(Arkbilde->GetSizeX(), Arkbilde->GetSizeY()) <= FMath::Min(16384, static_cast<int32>(GMaxTextureDimensions)); }

bool UPensel::Start()
{
	Arkbilde = LesBilde(TEXT("ark.png"), Ark, Arkskala, FOLKEPLASS); if (Arkbilde) { Arkmaal = FVector2f(Arkbilde->GetSizeX(), Arkbilde->GetSizeY()) / Arkskala; Arkbunn = Arkbilde->GetSizeY() / Arkskala - FOLKEPLASS; } Taakebilde = LesBilde(TEXT("taake.png"), Taakepensel, 2);
	const bool bBakke = Biter.Start(FPaths::ProjectContentDir() / TEXT("Bilder"));
	LesLinjer(TEXT("ark.txt"), [this](const FString& Navn, const FFigur& F)
	{
		if (Navn.StartsWith(TEXT("#"))) Bokstaver[FMath::Clamp(FCString::Atoi(*Navn.Mid(1)), 0, 255)] = F;
		else { Figurer.Add(Navn, F); if (Navn.EndsWith(TEXT("_v"))) Vinterfigurer.Add(Navn.LeftChop(2), F); }
	});
	return Arkbilde && Taakebilde && bBakke && Figurer.Num() > 50;
}

void UPensel::LastOpp(FIntPoint Hjorne, FIntPoint Storrelse, const TArray<FColor>& Bilde) const
{
	const int32 B = Storrelse.X * Arkskala, H = Storrelse.Y * Arkskala; FColor* Ut = static_cast<FColor*>(FMemory::Malloc(static_cast<SIZE_T>(B) * H * sizeof(FColor)));
	for (int32 J = 0; J < H; ++J) for (int32 I = 0; I < B; ++I) Ut[J * B + I] = Bilde[J / Arkskala * Storrelse.X + I / Arkskala];
	// skjermkortet henter bildet senere, så det ryddes først når det er brukt
	Arkbilde->UpdateTextureRegions(0, 1, new FUpdateTextureRegion2D(Hjorne.X * Arkskala, Hjorne.Y * Arkskala, 0, 0, B, H), B * sizeof(FColor), sizeof(FColor), reinterpret_cast<uint8*>(Ut), [](uint8* Data, const FUpdateTextureRegion2D* Del) { FMemory::Free(Data); delete Del; });
}

const FFigur* UPensel::Ferdig(const FString& Navn) const
{
	if (!Navn.StartsWith(TEXT("f_")) || Navn.StartsWith(TEXT("f_@"))) return nullptr;
	if (!bFerdigelest)
	{
		bFerdigelest = true; Folkebilde = LesBilde(TEXT("folkeark.png"), Folkeark, Arkskala); if (!Folkebilde) return nullptr;
		Folkemaal = FVector2f(Folkebilde->GetSizeX(), Folkebilde->GetSizeY()) / Arkskala; LesLinjer(TEXT("folkeark.txt"), [this](const FString& N, const FFigur& F) { FFigur Q = F; Q.bFolkeark = true; Ferdige.Add(N, Q); });
	}
	return Ferdige.Find(Navn);
}

const FFigur& UPensel::Finn(const FString& Navn) const
{
	if (const FFigur* F = Figurer.Find(Navn)) return *F;
	if (const FFigur* F = SettSammen(Navn)) return *F;
	if (const FFigur* F = Ferdig(Navn)) return *F;
	static TSet<FString> Meldt; if (!Meldt.Contains(Navn)) { Meldt.Add(Navn); UE_LOG(LogTemp, Error, TEXT("MANGLER FIGUR %s"), *Navn); }
	static const FFigur Tom{FVector2f(0, 0), FVector2f(1, 1), FVector2f(0, 0)}; return Tom;
}

void UPensel::Ny(const FGeometry& Plass)
{
	Brukt = 0; ++Runde; Nye = 0;
	Vindu = FVector2D(Plass.GetLocalSize()); Flytting = Plass.GetAccumulatedRenderTransform();
}

void UPensel::Kvad(FBunke& B, const FVector2f (&P)[4], const FVector2f (&U)[4], const FColor (&C)[4])
{
	if (bKutt) { Kvadkutt(B, P, U, C); return; }
	const SlateIndex N = B.Punkter.Num();
	for (int32 I = 0; I < 4; ++I) B.Punkter.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Flytting, P[I], U[I], FVector2f(1.0f, 1.0f), C[I]));
	B.Tall.Append({N, N + 1, N + 2, N, N + 2, N + 3});
}

// Kutter én kant om gangen, så figurer som svaier eller er vridd, også blir rette i kanten
void UPensel::Kvadkutt(FBunke& B, const FVector2f (&P)[4], const FVector2f (&U)[4], const FColor (&C)[4])
{
	struct FHjorne { FVector2f P, U; FLinearColor C; }; TArray<FHjorne, TInlineAllocator<12>> A, Ny; for (int32 I = 0; I < 4; ++I) A.Add({P[I], U[I], FLinearColor(C[I].R / 255.0f, C[I].G / 255.0f, C[I].B / 255.0f, C[I].A / 255.0f)});
	for (int32 Kant = 0; Kant < 4 && A.Num(); ++Kant)
	{
		const auto Inne = [&](const FHjorne& Q) { return Kant == 0 ? Q.P.X - Kutt0.X : Kant == 1 ? Kutt1.X - Q.P.X : Kant == 2 ? Q.P.Y - Kutt0.Y : Kutt1.Y - Q.P.Y; }; Ny.Reset(); // minst 0 er innenfor
		for (int32 I = 0; I < A.Num(); ++I)
		{
			const FHjorne &Q = A[I], &N = A[(I + 1) % A.Num()]; const float D = Inne(Q), E = Inne(N); if (D >= 0.0f) Ny.Add(Q);
			if ((D < 0.0f) != (E < 0.0f)) { const float T = D / (D - E); Ny.Add({Q.P + (N.P - Q.P) * T, Q.U + (N.U - Q.U) * T, Q.C + (N.C - Q.C) * T}); }
		}
		Swap(A, Ny);
	}
	if (A.Num() < 3) return;
	const SlateIndex N = B.Punkter.Num(); for (const FHjorne& Q : A) B.Punkter.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Flytting, Q.P, Q.U, FVector2f(1.0f, 1.0f), Q.C.ToFColor(false)));
	for (int32 I = 2; I < A.Num(); ++I) B.Tall.Append({N, static_cast<SlateIndex>(N + I - 1), static_cast<SlateIndex>(N + I)});
}

UPensel::FBunke& UPensel::Bunke(const FSlateBrush& Bilde)
{
	if (Brukt > 0 && Bunker[Brukt - 1]->Bilde == &Bilde) return *Bunker[Brukt - 1];
	if (Brukt == Bunker.Num()) Bunker.Add(MakeUnique<FBunke>());
	FBunke& B = *Bunker[Brukt++]; B.Bilde = &Bilde; B.Punkter.Reset(); B.Tall.Reset(); return B;
}

FIntRect UPensel::Synlig() const
{
	constexpr double R = 32.0; const FVector2D Halv = Vindu * 0.5 / Skala;
	if (bKutt) { const FVector2D A = Midt + FVector2D(Kutt0) / Skala - Halv, B = Midt + FVector2D(Kutt1) / Skala - Halv; return FIntRect(FMath::FloorToInt32(A.X / R), FMath::FloorToInt32(A.Y / R), FMath::CeilToInt32(B.X / R), FMath::CeilToInt32(B.Y / R)); }
	return FIntRect(FMath::FloorToInt32((Midt.X - Halv.X) / R), FMath::FloorToInt32((Midt.Y - Halv.Y) / R), FMath::CeilToInt32((Midt.X + Halv.X) / R), FMath::CeilToInt32((Midt.Y + Halv.Y) / R));
}

void UPensel::Land(const FLand& L, const FIntRect& Del, TFunctionRef<FLinearColor(double, double)> Lys, double Sno, double Tid, bool bBytter)
{
	constexpr double R = 32.0; constexpr int32 N = FBakke::RUTER; FIntRect S = Synlig(); S.Clip(Del); if (S.IsEmpty()) return;
	// lyset regnes ut én gang i hvert rutehjørne
	const int32 Nx = S.Width() + 1, Ny = S.Height() + 1; Lysnett.SetNumUninitialized(Nx * Ny); for (int32 Y = 0; Y < Ny; ++Y) for (int32 X = 0; X < Nx; ++X) Lysnett[Y * Nx + X] = Lys((S.Min.X + X) * R, (S.Min.Y + Y) * R);
	const auto Ned = [](int32 V) { return FMath::FloorToInt32(static_cast<double>(V) / N); }; const int32 X0 = Ned(S.Min.X), X1 = Ned(S.Max.X - 1), Y0 = Ned(S.Min.Y), Y1 = Ned(S.Max.Y - 1); Biter.Ny();
	for (int32 V = Sno >= 1.0 ? 1 : 0; V < (Sno > 0.0 ? 2 : 1); ++V) for (int32 By = Y0; By <= Y1; ++By) for (int32 Bx = X0; Bx <= X1; ++Bx)
	{
		const FSlateBrush* Bilde = Biter.Bit(L, Bx, By, V > 0); if (!Bilde) continue;
		// bakken, og så vannet som renner oppå den, i det samme lyset
		for (const FSlateBrush* Lag : {Bilde, Biter.Vann(Bx, By, V > 0, Tid)})
		{
			if (!Lag) continue;
			FBunke& B = Bunke(*Lag); FIntRect D(Bx * N, By * N, (Bx + 1) * N, (By + 1) * N); D.Clip(S); const SlateIndex Forst = B.Punkter.Num(); const int32 Mx = D.Width() + 1;
			const auto Lyset = [&](int32 X, int32 Y) { FLinearColor F = Lysnett[(Y - S.Min.Y) * Nx + X - S.Min.X]; if (V > 0 && Sno < 1.0) { const double U = FMath::Frac(FMath::Sin(X * 127.1 + Y * 311.7) * 43758.5453); F.A *= static_cast<float>(FMath::Clamp(Sno * 1.6 - U * 0.6, 0.0, 1.0)); } return F.GetClamped().ToFColor(false); }; // snøen legger seg ujevnt
			if (bKutt) // hver rute for seg, så den kan kuttes
			{
				for (int32 Y = D.Min.Y; Y < D.Max.Y; ++Y) for (int32 X = D.Min.X; X < D.Max.X; ++X) { FVector2f P[4], U[4]; FColor C[4]; for (int32 I = 0; I < 4; ++I) { const int32 A = X + (I == 1 || I == 2), E = Y + (I > 1); P[I] = Pa(FVector2D(A, E) * R); U[I] = FVector2f(static_cast<float>(A - Bx * N) / N, static_cast<float>(E - By * N) / N); C[I] = Lyset(A, E); } Kvad(B, P, U, C); }
				continue;
			}
			for (int32 Y = D.Min.Y; Y <= D.Max.Y; ++Y) for (int32 X = D.Min.X; X <= D.Max.X; ++X)
				B.Punkter.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Flytting, Pa(FVector2D(X, Y) * R), FVector2f(static_cast<float>(X - Bx * N) / N, static_cast<float>(Y - By * N) / N), FVector2f(1.0f, 1.0f), Lyset(X, Y)));

			for (int32 Y = 0; Y < D.Height(); ++Y) for (int32 X = 0; X < D.Width(); ++X) { const SlateIndex P = Forst + Y * Mx + X; B.Tall.Append({P, P + 1, P + Mx + 1, P, P + Mx + 1, P + Mx}); }
		}
	}
	// én bit rett utenfor utsnittet lages på forhånd, så det ikke hakker når kameraet flytter seg
	FIntRect Ut(FMath::Max(X0 - 1, Ned(Del.Min.X)), FMath::Max(Y0 - 1, Ned(Del.Min.Y)), FMath::Min(X1 + 1, Ned(Del.Max.X - 1)), FMath::Min(Y1 + 1, Ned(Del.Max.Y - 1)));
	for (int32 By = Ut.Min.Y; By <= Ut.Max.Y; ++By) for (int32 Bx = Ut.Min.X; Bx <= Ut.Max.X; ++Bx) if (Bx < X0 || Bx > X1 || By < Y0 || By > Y1) Biter.Bit(L, Bx, By, Sno > 0.0, true);
	// når snøen kommer eller går, trengs hele utsnittet på nytt i ett bilde. Derfor er én og én bit laget alt
	if (bBytter && (Sno <= 0.0 || Sno >= 1.0)) { const int32 Bredt = X1 - X0 + 1; Nestebit = (Nestebit + 1) % (Bredt * (Y1 - Y0 + 1)); Biter.Bit(L, X0 + Nestebit % Bredt, Y0 + Nestebit / Bredt, Sno <= 0.0, true); }
}

void UPensel::Taake(TFunctionRef<float(int32, int32)> Tett, const FLinearColor& Lys)
{
	constexpr double R = 32.0; const FIntRect S = Synlig(); const int32 Nx = S.Width() + 1, Ny = S.Height() + 1; TArray<float, TInlineAllocator<4096>> D; D.SetNumUninitialized(Nx * Ny); bool bNoe = false;
	for (int32 Y = 0; Y < Ny; ++Y) for (int32 X = 0; X < Nx; ++X) { const float T = Tett(S.Min.X + X, S.Min.Y + Y); D[Y * Nx + X] = T; bNoe |= T > 0.003f; }
	if (!bNoe) return;
	// bildet er 16 ruter og gjentas. Slate gjentar ikke bilder selv, så hver rute får sin plass i det
	FBunke& B = Bunke(Taakepensel);
	for (int32 Y = 0; Y + 1 < Ny; ++Y) for (int32 X = 0; X + 1 < Nx; ++X)
	{
		FVector2f P[4], U[4]; FColor C[4]; float Sum = 0.0f; for (int32 I = 0; I < 4; ++I) { const int32 A = X + (I == 1 || I == 2), E = Y + (I > 1); const FVector2D V(S.Min.X + A, S.Min.Y + E); FLinearColor F = Lys; F.A = D[E * Nx + A]; Sum += F.A; P[I] = Pa(V * R); U[I] = FVector2f(((S.Min.X + X) & 15) + A - X, ((S.Min.Y + Y) & 15) + E - Y) / 16.0f; C[I] = F.GetClamped().ToFColor(false); }
		if (Sum > 0.003f) Kvad(B, P, U, C);
	}
}

void UPensel::SettKart(const TArray<FColor>& Tall, int32 B, int32 H)
{
	if (!Kartbilde || Kartbilde->GetSizeX() != B || Kartbilde->GetSizeY() != H)
	{
		Kartbilde = UTexture2D::CreateTransient(B, H, PF_B8G8R8A8); if (!Kartbilde) return;
		Kartbilde->SRGB = true; Kartbilde->Filter = TF_Nearest; Kartbilde->AddressX = Kartbilde->AddressY = TA_Clamp; SendBilde(Kartbilde); Kartpensel.SetResourceObject(Kartbilde); Kartpensel.DrawAs = ESlateBrushDrawType::Image; Kartpensel.ImageSize = FVector2D(B, H);
	}
	FColor* Data = static_cast<FColor*>(FMemory::Malloc(Tall.Num() * sizeof(FColor))); FMemory::Memcpy(Data, Tall.GetData(), Tall.Num() * sizeof(FColor));
	Kartbilde->UpdateTextureRegions(0, 1, new FUpdateTextureRegion2D(0, 0, 0, 0, B, H), B * sizeof(FColor), sizeof(FColor), reinterpret_cast<uint8*>(Data), [](uint8* D, const FUpdateTextureRegion2D* Q) { FMemory::Free(D); delete Q; });
}

void UPensel::Kart(FVector2D Hjorne, FVector2D S)
{
	if (!Kartbilde) return;
	const FVector2f P[4] = {Pa(Hjorne), Pa(Hjorne + FVector2D(S.X, 0.0)), Pa(Hjorne + S), Pa(Hjorne + FVector2D(0.0, S.Y))}, U[4] = {FVector2f(0, 0), FVector2f(1, 0), FVector2f(1, 1), FVector2f(0, 1)}; const FColor C[4] = {FColor::White, FColor::White, FColor::White, FColor::White}; Kvad(Bunke(Kartpensel), P, U, C);
}

void UPensel::Utsnitt(const FSlateBrush& Bilde, FVector2D H, FVector2D S, FVector2D Uv0, FVector2D Uv1, const FLinearColor (&Tone)[4])
{
	const FVector2f P[4] = {Pa(H), Pa(H + FVector2D(S.X, 0.0)), Pa(H + S), Pa(H + FVector2D(0.0, S.Y))}, U[4] = {FVector2f(Uv0), FVector2f(FVector2D(Uv1.X, Uv0.Y)), FVector2f(Uv1), FVector2f(FVector2D(Uv0.X, Uv1.Y))};
	if (P[2].X < 0.0f || P[2].Y < 0.0f || P[0].X > Vindu.X || P[0].Y > Vindu.Y) return;
	FColor C[4]; for (int32 I = 0; I < 4; ++I) C[I] = Tone[I].GetClamped().ToFColor(false);
	Kvad(Bunke(Bilde), P, U, C);
}

void UPensel::Figur(const FFigur& F, FVector2D Sted, const FStil& S)
{
	const double B = F.Storrelse.X * S.Skala.X, H = F.Storrelse.Y * S.Skala.Y, Fx = (S.bSpeil ? F.Storrelse.X - F.Fot.X : F.Fot.X) * S.Skala.X, Fy = F.Fot.Y * S.Skala.Y;
	const FVector2f M = Pa(Sted); const float Rom = static_cast<float>((B + H) * Skala);
	if (M.X < -Rom || M.Y < -Rom || M.X > Vindu.X + Rom || M.Y > Vindu.Y + Rom || S.Tone.A <= 0.003f) return;
	double Si, Co; FMath::SinCos(&Si, &Co, FMath::DegreesToRadians(S.Vinkel));
	// det som vises av ruten, i andeler av bredden og høyden. Bare den delen som hører til bildet, tegnes
	const FVector2f A = (F.Fra - F.Hjorne) / F.Storrelse, E = (F.Til - F.Hjorne) / F.Storrelse; const float X0 = FMath::Max(0.0f, A.X), X1 = FMath::Min(1.0f, E.X), Y0 = FMath::Max(S.Topp, A.Y), Y1 = FMath::Min(S.Bunn, E.Y); if (X0 >= X1 || Y0 >= Y1) return;
	FVector2f P[4], U[4]; const FColor K = S.Tone.GetClamped().ToFColor(false); const FColor C[4] = {K, K, K, K};
	for (int32 I = 0; I < 4; ++I)
	{
		const float H1 = (I == 1 || I == 2) != S.bSpeil ? X1 : X0, V = I > 1 ? Y1 : Y0;
		const double X = (S.bSpeil ? 1.0 - H1 : H1) * B - Fx + S.Svai * (1.0 - V), Y = V * H - Fy;
		P[I] = Pa(Sted + FVector2D(X * Co - Y * Si, X * Si + Y * Co));
		U[I] = (F.Hjorne + FVector2f(H1, V) * F.Storrelse) / (F.bFolkeark ? Folkemaal : Arkmaal);
	}
	Kvad(Bunke(F.bFolkeark ? Folkeark : Ark), P, U, C);
}

void UPensel::Paabakken(const FFigur& F, FVector2D Sted, TFunctionRef<FLinearColor(double, double)> Lys)
{
	constexpr double R = 32.0; const FVector2D Null = Sted - FVector2D(F.Fot), A(FMath::Max(F.Fra.X - F.Hjorne.X, 0.0f), FMath::Max(F.Fra.Y - F.Hjorne.Y, 0.0f)), E(FMath::Min(F.Til.X - F.Hjorne.X, F.Storrelse.X), FMath::Min(F.Til.Y - F.Hjorne.Y, F.Storrelse.Y));
	const FVector2D V0 = Null + A, V1 = Null + E; FIntRect S(FMath::FloorToInt32(V0.X / R), FMath::FloorToInt32(V0.Y / R), FMath::CeilToInt32(V1.X / R), FMath::CeilToInt32(V1.Y / R)); S.Clip(Synlig()); if (S.IsEmpty()) return;
	for (int32 Y = S.Min.Y; Y < S.Max.Y; ++Y) for (int32 X = S.Min.X; X < S.Max.X; ++X)
	{
		FVector2f P[4], U[4]; FColor C[4]; FLinearColor L[4]; for (int32 I = 0; I < 4; ++I) L[I] = Lys((X + (I == 1 || I == 2)) * R, (Y + (I > 1)) * R);
		for (int32 I = 0; I < 4; ++I)
		{
			const FVector2D V(FMath::Clamp((X + (I == 1 || I == 2)) * R, V0.X, V1.X), FMath::Clamp((Y + (I > 1)) * R, V0.Y, V1.Y)); const float Fx = static_cast<float>(V.X / R - X), Fy = static_cast<float>(V.Y / R - Y); // ruter i kanten er klippet, og lyset er da et sted mellom hjørnene
			P[I] = Pa(V); U[I] = (F.Hjorne + FVector2f(V - Null)) / Arkmaal; C[I] = FMath::Lerp(FMath::Lerp(L[0], L[1], Fx), FMath::Lerp(L[3], L[2], Fx), Fy).GetClamped().ToFColor(false);
		}
		Kvad(Bunke(Ark), P, U, C);
	}
}

void UPensel::Flate(FVector2D Hjorne, FVector2D Storrelse, const FLinearColor& Tone)
{
	static const FString Hvit(TEXT("hvit")); const FFigur& F = Finn(Hvit); const FVector2f M = (F.Hjorne + F.Storrelse * 0.5f) / Arkmaal;
	const FVector2f P[4] = {Pa(Hjorne), Pa(Hjorne + FVector2D(Storrelse.X, 0.0)), Pa(Hjorne + Storrelse), Pa(Hjorne + FVector2D(0.0, Storrelse.Y))}, U[4] = {M, M, M, M};
	const FColor K = Tone.GetClamped().ToFColor(false); const FColor C[4] = {K, K, K, K}; Kvad(Bunke(Ark), P, U, C);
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
			Kvad(Bunke(Ark), P, U, C);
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
	Sted.Y -= 1.5 * Str; // bokstavene har luft over seg i arket, til prikker og ringer. Uten dette står all tekst for lavt i knapper og rader
	for (int32 Lag = bSkygge ? 0 : 1; Lag < 2; ++Lag)
	{
		const double Y = Sted.Y + (Lag ? 0.0 : Str), Yp = Pa(FVector2D(0.0, Y)).Y, Yhel = Y + (FMath::RoundToDouble(Yp) - Yp) / Skala; // på en hel piksel, så bokstavene blir like skarpe overalt
		double X = FMath::RoundToDouble(Sted.X - Bredde(Ord, Str) * Justering); FStil S; S.Skala = FVector2D(Str, Str); /* bokstavene ligger tett i arket. Den øverste raden er tom, og halve klippes bort, så bunnen av den over ikke blir med som en tynn strek */ S.Tone = Lag ? Tone : FLinearColor(0.02f, 0.02f, 0.06f, 0.6f * Tone.A);
		for (const TCHAR C : Ord)
		{
			if (C == ' ') { X += 4.0 * Str; continue; }
			const FFigur& F = Bokstaver[C < 256 ? C : '?']; S.Topp = 0.5f / F.Storrelse.Y; Figur(F, FVector2D(X, Yhel), S); X += (F.Storrelse.X + 1.0) * Str;
		}
	}
}

void UPensel::Send(FSlateWindowElementList& Ut, const FGeometry& Plass, int32& Lag)
{
	for (int32 I = 0; I < Brukt; ++I) if (const FBunke& B = *Bunker[I]; !B.Tall.IsEmpty()) FSlateDrawElement::MakeCustomVerts(Ut, ++Lag, FSlateApplication::Get().GetRenderer()->GetResourceHandle(*B.Bilde), B.Punkter, B.Tall, nullptr, 0, 0);
}

bool UPensel::Les(const FString& Nokkel, const FString& Sti, int32 Ganger)
{
	const TSharedPtr<FSlateBrush> F = MakeShared<FSlateBrush>(); UTexture2D* T = LesFil(Sti, *F, Ganger); if (!T) { Glem(Nokkel); return false; }
	F->ImageSize = FVector2D(T->GetSizeX(), T->GetSizeY()) / Ganger; Lose.Add(Nokkel, T); Penslene.Add(Nokkel, F); return true;
}

void UPensel::Bilde(const FString& Nokkel, FVector2D H, FVector2D S, const FLinearColor& Tone, float Topp, float Bunn)
{
	const TSharedPtr<FSlateBrush>* F = Penslene.Find(Nokkel); if (!F) return;
	const FVector2f P[4] = {Pa(H), Pa(H + FVector2D(S.X, 0.0)), Pa(H + S), Pa(H + FVector2D(0.0, S.Y))}, U[4] = {{0.0f, Topp}, {1.0f, Topp}, {1.0f, Bunn}, {0.0f, Bunn}};
	const FColor K = Tone.GetClamped().ToFColor(false); const FColor C[4] = {K, K, K, K}; Kvad(Bunke(**F), P, U, C);
}
