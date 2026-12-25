// Hvordan hver ting på kartet tegnes. En ny ting får sin egen gren i TegnTing, og en egen fil når den er mer enn noen linjer, som husene i Husbilde
#include "Tegnehjelp.h"
#include "Aakertegn.h"
#include "Natur.h"
#include "Husbilde.h"

using namespace gard;
using namespace tegning;

namespace
{
const TCHAR* Sandfigur(int32 Fro) { static const TCHAR* S[] = {TEXT("sandstein0"), TEXT("sandstein4"), TEXT("sandstein1"), TEXT("sandstein2"), TEXT("sandstein3")}; return S[Fro % 5]; } // i ørkenen ligger bergene enkeltvis. De andre er knauser, se Bergbilde
}

void ASkog::TegnTing(const Ting& T)
{
	if (Bygd.Markert(T.id)) Merkene.push_back(T.id); // merket tegnes til slutt, så skogen ikke dekker det
	const FVector2D Fot((T.x + T.b * 0.5) * R, (T.y + T.h) * R - 4.0); const FLinearColor L = Lys(Fot.X, Fot.Y); FStil S; S.Tone = L; const int32 Fro = T.x * 131 + T.y * 17;
	const bool bJobb = Arbeid.Contains(T.id);
	const double Slag1 = FMath::Fmod(Tid * 1.7, 1.0), Rist = bJobb && Fart > 0 && !bMeny ? FMath::Exp(-Slag1 * 5.0) * FMath::Sin(Slag1 * 40.0) * 5.0 : 0.0;
	const bool bV = Sno > 0.15 + 0.7 * Slump(Fro, 9);
	const auto Skyg = [&](double B, double H, float A) { FStil K; K.Skala = FVector2D(B, H); K.Tone = FLinearColor(1, 1, 1, A); P->Figur(TEXT("skygge"), Fot, K); };
	switch (T.slag)
	{
	case Slag::Tre:
	{
		// trær foran folk og hytter blir gjennomsiktige, så ingen blir borte i skogen
		const FVector2D F = Trefot(T), M = Tremaal(Planteart(T.x, T.y), Fro); double D = 1.0;
		for (const FVector2D& V : Synlige) { const double X = FMath::Abs(V.X - F.X) / (50.0 * M.X), Y = (F.Y - V.Y) / (112.0 * M.Y); if (Y > -0.02) D = FMath::Min(D, FMath::Clamp(FMath::Max(X, Y) * 3.0 - 2.0, 0.0, 1.0)); }
		// og de slipper fram jorder, tomter og hauger rett bak seg, og stein litt mindre
		for (int32 J = 1; J < 4; ++J) for (int32 I = -1; I < 2; ++I) if (const Ting* B = Bygd.Paa(T.x + I, T.y - J)) if (B->slag == Slag::Aaker || B->slag == Slag::Tomt || B->slag == Slag::Haug) D = FMath::Min(D, 0.12); else if (B->slag == Slag::Berg) D = FMath::Min(D, 0.45);
		const bool bMaal = Maal == FIntPoint(T.x, T.y);
		TegnTre(F, Fro, Planteart(T.x, T.y), Rist + (bMaal ? FMath::Sin(Tid * 22.0) * 1.5 : 0.0), 0.0, static_cast<float>(0.28 + 0.72 * D), true); break;
	}
	case Slag::Spire: Skyg(0.6, 0.6, 0.3f); P->Figur(TEXT("stubbe"), bV, Fot, S); break;
	case Slag::Berg:
	 if (Bygd.BiomPaa(T.x, T.y) == Biom::Kilder) // terrasser med vann i, og geysirer som spruter av og til
	 {
		const Kart::Punkt H = Bygd.Starthjorne(); const uint32 Verden = Bygd.Startkart() ? Bygd.Startkart()->fro : 0; const villfare::Kildestein Hva = villfare::Steinen(Verden, T.x - H.x, T.y - H.y); S.bSpeil = Slump(Fro, 2) > 0.5; const double Str = 0.8 + 0.3 * Slump(Fro, 5); S.Skala = FVector2D(Str, Str); const FVector2D F = Fot + FVector2D(Rist * 0.4, 0);
		if (Hva == villfare::Kildestein::Svovel) { Skyg(1.7 * Str, 1.0, 0.3f); S.Skala = FVector2D(1.5, 1.5) * Str; P->Figur(TEXT("svovel"), bV, F, S); break; }
		if (Hva == villfare::Kildestein::Basseng) { Skyg(2.0 * Str, 1.1, 0.3f); P->Figur(TEXT("basseng"), bV, F, S); Damp(F - FVector2D(0, 18.0 * Str), Fro, 3, 18.0, L); break; }
		if (Hva == villfare::Kildestein::Terrasse) { Skyg(2.9 * Str, 1.6 * Str, 0.3f); P->Figur(Slump(Fro, 25) < 0.5 ? TEXT("terrasse1") : TEXT("terrasse0"), bV, F, S); Damp(F - FVector2D(0, 62.0 * Str), Fro, 4, 14.0, L); Damp(F - FVector2D(0, 22.0 * Str), Fro + 3, 3, 40.0, L); break; }
		// den følger klokka i bygda, så det som synes, er det som brenner. Rett før den spruter, rumler den: vannet bobler i munnen og dampen blir tykk
		const int32 N = villfare::Utbrudd(Verden, T.x - H.x, T.y - H.y, Bygd.tikk); const bool bRumler = N < 0 && N >= -villfare::GEYSIR_RUMLER; const double Opp = N >= 0 ? FMath::Min(1.0, (N + 1) * 0.25) * FMath::Min(1.0, (villfare::GEYSIR_SPRUTER - N) * 0.09) * (0.86 + 0.14 * FMath::Sin(Tid * 11.0)) : bRumler ? 0.07 + 0.05 * FMath::Sin(Tid * 17.0) : 0.0; const FVector2D Munn = F - FVector2D(0, 23.0 * Str);
		Skyg(1.8 * Str, 1.0, 0.3f); if (Opp > 0.02) { FStil G; G.Tone = L; G.Skala = FVector2D(Str * (0.8 + 0.2 * Opp), Str * 1.25 * Opp); G.bSpeil = FMath::Fmod(Tid * 9.0, 2.0) > 1.0; P->Figur(TEXT("geysirstraale"), Munn + FVector2D(0, 3), G); } P->Figur(TEXT("geysir"), bV, F, S); Damp(Munn - FVector2D(0, 50.0 * Opp), Fro, Opp > 0.0 ? 7 : 3, bRumler ? 14.0 : 6.0 + 12.0 * Opp, L); break;
	 }
	 if (Bygd.BiomPaa(T.x, T.y) == Biom::Salt) { static const TCHAR* const Navn[] = {TEXT("saltstein0"), TEXT("saltstein1"), TEXT("saltstein2")}; const double Str = 0.72 + 0.3 * Slump(Fro, 5); Skyg(2.0 * Str, 1.1, 0.25f); S.Skala = FVector2D(Str, Str); S.bSpeil = Slump(Fro, 2) > 0.5; P->Figur(Navn[static_cast<int32>(Slump(Fro, 21) * 3.0) % 3], bV, Fot + FVector2D(Rist * 0.4, 0), S); break; }
	 Skyg(1.1, 1.0, 0.4f); S.Skala = FVector2D(0.86, 0.8 + 0.12 * FMath::Min(T.mengde, 40) / 40.0) * (0.86 + 0.42 * Slump(Fro, 5)); // ulike og litt skjeve, så de ikke ser ut som ruter
	 S.bSpeil = Slump(Fro, 2) > 0.5; P->Figur(Sandfigur(Fro), bV, Fot + FVector2D(Rist * 0.4 + (Slump(Fro, 6) - 0.5) * 14.0, -6.0 * Slump(Fro, 7)), S); break;
	case Slag::Haug: { int32 N = 0; Skyg(0.7, 0.7, 0.3f); for (int32 V = 0; V < VARER; ++V) for (int32 I = 0; I < FMath::Min(5, (T.varer[V] + 1) / 2); ++I, ++N) P->Figur(Varefigur[V], Fot + FVector2D((N % 3 - 1) * 9.0 + (N / 3 % 2) * 4.0, -(N / 3) * 6.0), S); break; }
	case Slag::Lager:
	{
		Skyg(2.3, 1.2, 0.4f); TegnBygning(T, Fot, S, bV, Rist); FStil K; K.Tone = L; K.Skala = FVector2D(0.92, 0.92);
		for (int32 V = 0; V < VARER; ++V) for (int32 I = 0; I < FMath::Min(20, FMath::CeilToInt(20.0 * FMath::Sqrt(static_cast<double>(T.varer[V]) / Bygd.Rommer(T)))); ++I) P->Figur(Varefigur[V], Fot + FVector2D(-33.0 + V * 66.0 / (VARER - 1) + (I % 2) * 8.0 - 4.0, -12.0 - (I / 2) * 6.0), K);
		if (Lagerbrann.Id() == T.id) Lagerbrann.Tegn(*P, Fot, Bygd.Trinnet(T.id).nivaa, Tid, L);
		break;
	}
	case Slag::Sted:
	{
		static const TCHAR* const Bilde[] = {TEXT("sted_bier"), TEXT("sted_vrak"), TEXT("sted_skute"), TEXT("sted_knokler"), TEXT("sted_kilde"), TEXT("sted_krystaller"), TEXT("sted_drivgods")}; static_assert(UE_ARRAY_COUNT(Bilde) == steder::SLAG);
		const auto I = Bygd.steder.poster.find(T.mengde); if (I == Bygd.steder.poster.end()) break;
		const steder::Slag Hva = I->second.sted.slag; Skyg(T.b * 0.8, 0.7 + 0.25 * T.h, 0.35f); if (Hva == steder::Slag::Krystaller) S.Tone = FMath::Lerp(L, FLinearColor::White, 0.6f); P->Figur(Bilde[static_cast<int32>(Hva)], bV, Fot, S);
		if (Hva == steder::Slag::Krystaller) { FStil G; const float Puls = static_cast<float>(0.5 + 0.12 * FMath::Sin(Tid * 1.3 + Fro)); G.Skala = FVector2D(1.9, 1.5); G.Tone = Farge(0xa89cff, Puls * (Klokke(Bygd.tikk) > 1230.0 ? 0.7f : 0.3f)); P->Figur(TEXT("glod"), Fot - FVector2D(0, 36), G); } // lyser i mørket
		if (Hva == steder::Slag::Kilde) for (int32 K = 0; K < 5; ++K) { const double Q = FMath::Fmod(Tid * 0.22 + K * 0.2, 1.0); FStil G; G.Skala = FVector2D(0.35 + 0.35 * Q, 0.4 + 0.5 * Q); G.Tone = FLinearColor(1, 1, 1, static_cast<float>(0.5 * FMath::Sin(Q * UE_DOUBLE_PI))); P->Figur(TEXT("taake"), Fot + FVector2D((K * 2 % 5 - 2) * 13.0 + FMath::Sin(Tid * 0.7 + K) * 4.0, -26.0 - Q * 46.0), G); } // damp
		break;
	}
	case Slag::Sankerhytte: case Slag::Skogvokterhytte: Skyg(2.4, 1.3, 0.4f); TegnBygning(T, Fot, S, bV, Rist); TegnHyttevarer(T, Fot, S); break;
	case Slag::Gruvehus: Skyg(2.5, 1.3, 0.4f); TegnVerksted(T, bV, Fot, S); break;
	case Slag::Smie: Skyg(3.6, 1.8, 0.45f); TegnVerksted(T, bV, Fot, S); break;
	case Slag::Vakttaarn: Skyg(2.0, 1.2, 0.4f); TegnVerksted(T, bV, Fot, S); break;
	case Slag::Legehytte: Skyg(2.5, 1.3, 0.4f); P->Figur(Byggbilde(T.slag), bV, Fot, S); break;
	case Slag::Fakkel: Skyg(0.4, 0.4, 0.3f); TegnVerksted(T, bV, Fot, S); break;
	case Slag::Plante: { const bool bStor = T.mengde * 2 >= tall::TRE_VOKSER; Skyg(bStor ? 0.7 : 0.4, 0.5, 0.3f); S.Svai = FMath::Sin(Tid * 1.4 + T.x) * 1.2; P->Figur(bStor ? TEXT("plante1") : TEXT("plante0"), bV, Fot, S); break; }
	case Slag::Skole: Skyg(4.3, 1.9, 0.45f); S.Skala = FVector2D(HS, HS); P->Figur(TEXT("skole"), bV, Fot + FVector2D(0, 2), S); break;
	case Slag::Kro: Skyg(4.3, 1.9, 0.45f); TegnKro(T, bV, Fot + FVector2D(0, 2), L); break;
	case Slag::Hus: Skyg(0.9 * T.b, 1.9, 0.45f); Tegnhus(T, L); break;
	case Slag::Mur: case Slag::Port: TegnMur(T, 1, S); break;
	case Slag::Tomt:
	{
		if (T.blir == Slag::Brygge) { const FVector2D H(T.x * R, T.y * R), B(T.b * R, T.h * R); for (int32 I = 0; I < 4; ++I) P->Figur(TEXT("stake"), H + FVector2D(I % 2 ? B.X - 4 : 4, I / 2 ? B.Y : 8), S); const auto [X, Y] = Bygd::Bryggefot(T); for (int32 I = 0; I < T.varer[VED]; ++I) P->Figur(TEXT("i_0"), FVector2D((X + 0.5) * R - 30.0 + (I % 4) * 9.0, (Y + 0.9) * R - (I / 4) * 6.0), S); break; } // plankene tegnes av Bryggeflate, og veden venter på land
		if (Bygd::ErMur(T.blir)) { TegnMur(T, 1, S); if (T.arbeid == Bygd::Arbeid(T.blir)) for (int32 I = 0; I < T.varer[VED]; ++I) P->Figur(TEXT("i_0"), Fot + FVector2D((I % 2) * 10.0 - 5.0, -2.0 - (I / 2) * 5.0), S); break; }
		const double Gjort = 1.0 - T.arbeid / static_cast<double>(FMath::Max(1, Bygd.Trengs(T).arbeid));
		const FVector2D H(T.x * R + 3, T.y * R + 3), B(T.b * R - 6, T.h * R - 6); P->Flate(H, B, Gang(Farge(0x5a3a2c, 0.75f), L)); for (int32 I = 0; I < 4; ++I) P->Figur(TEXT("stake"), H + FVector2D(I % 2 ? B.X : 0, I / 2 ? B.Y : 6), S); P->Flate(H - FVector2D(0, 6), FVector2D(B.X, 1.5), Gang(Farge(0xf1e4c3), L)); P->Flate(H + FVector2D(0, B.Y - 12), FVector2D(B.X, 1.5), Gang(Farge(0xf1e4c3), L));
		FStil K; if (T.blir == Slag::Hus || T.blir == Slag::Skole || T.blir == Slag::Kro) K.Skala = FVector2D(HS, HS); K.Tone = Klar(L, 0.16f); const auto Tegn = [&](FVector2D F) { if (T.blir == Slag::Vakttaarn) TegnBygning(T.blir, false, F, K); else P->Figur(*Byggbildet(T.blir, 1, T.id), false, F, K); }; Tegn(Fot); if (Gjort > 0.0) { K.Tone = L; K.Topp = static_cast<float>(1.0 - Gjort); Tegn(Fot + FVector2D(Rist * 0.2, 0)); } // reiser seg nedenfra
		if (Gjort <= 0.0) { for (int32 I = 0; I < T.varer[VED]; ++I) P->Figur(TEXT("i_0"), H + FVector2D(18 + (I % 2) * 22.0, B.Y - 8 - (I / 2) * 6.0), S); for (int32 I = 0; I < T.varer[STEIN]; ++I) P->Figur(TEXT("i_1"), H + FVector2D(B.X - 14 - (I % 2) * 18.0, B.Y - 8 - (I / 2) * 8.0), S); }
		break;
	}
	case Slag::Baal:
	{
		if (!Slukket(T)) S.Tone = FLinearColor::White; const bool bFat = Bytrinnet.Baalet() == T.id && Bytrinnet.HarBunn() && FPlassbilde::Ildfat(Bytrinnet.Trinn()); if (bFat) { S.Tone = L; FPlassbilde::TegnIldfat(*P, Bytrinnet.Midt(), bV, S); } else P->Figur(TEXT("baal"), bV, Fot, S);
		const FVector2D Ild = bFat ? FPlassbilde::Ildsted(Bytrinnet.Midt(), Bytrinnet.Trinn()) : Fot; if (Slukket(T) || Aandvarsel(T.id, Ild)) break; FStil G; G.Skala = FVector2D(1.6, 1.2); G.Tone = Farge(0xff9a3c, 0.32f); P->Figur(TEXT("glod"), Ild - FVector2D(0, 20), G);
		const uint32 F[] = {0, 1, 2}; for (const uint32 I : F) for (int32 J = -1; J < 2; ++J) { FStil K; const double Fa = Tid * (9.0 + I * 2.0) + J * 2.1 + I; K.Skala = FVector2D(0.62 + 0.08 * FMath::Sin(Fa), (J ? 0.62 : 1.0) * (0.95 + 0.18 * FMath::Sin(Fa * 1.3))); K.Svai = FMath::Sin(Fa * 0.7) * 4.0; P->Figur(*FString::Printf(TEXT("flamme%d"), I), Ild + FVector2D(J * 9.0, -8 + I * 1.0), K); }
		break;
	}
	case Slag::Aaker:
	{
		if (!T.saadd) { if (T.mengde) aaker::Plante(*P, T.x, T.y, T.mengde == Bygd::STUBB ? aaker::STUBB : aaker::VISSEN, bV, Fot + FVector2D(0, 2), S, T.avling); break; }
		const bool bModen = T.mengde >= Bygd::Moden(T); const int32 Trinn = aaker::Stadium(static_cast<double>(T.mengde) / Bygd::Moden(T)); if (Trinn > 1) S.Svai = FMath::Sin(Tid * 1.6 + T.x) * (Trinn > 3 ? 1.0 : 1.6); if (bModen) S.Skala = FVector2D(1.0, 1.0 + 0.03 * FMath::Sin(Tid * 3.0 + T.x * 2)); aaker::Plante(*P, T.x, T.y, Trinn, bV, Fot + FVector2D(0, 2), S, T.avling);
		if (bModen && Slump(T.x, static_cast<int32>(Tid * 2.0) + T.y) > 0.9) P->Figur(TEXT("prikk"), Fot + FVector2D(6, -26));
		break;
	}
	}
}

bool ASkog::Slukket(const Ting& T) const { return Bygd.Tid() == Aarstid::Vinter && T.varme <= 0 && Bygd.Antall(VED) == 0; }
