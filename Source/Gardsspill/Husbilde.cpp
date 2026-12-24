#include "Husbilde.h"
#include "Tegnehjelp.h"

using namespace tegning;

namespace husbilde
{
enum EDel : int32 { VEGG, ETASJE = VEGG + 3, ROM = ETASJE + 3, HTAK = ROM + 3, ROMTAK = HTAK + 6, DOR = ROMTAK + 6, PIPE = DOR + 4, VINDU, LYSVINDU, LYKT, LYSLYKT, BLOMSTER, VIMPLER, STILLAS, TAKSNO, ROMTAKSNO, VEGGSNO, ROMSNO, KANT, SLITT = KANT + 6, SOT = SLITT + 6, ILD = SOT + 2, ROYK = ILD + 9, BRUTT = ROYK + 3, ANTALL };
const TCHAR* const Navn[] = {TEXT("h_vegg_tommer"), TEXT("h_vegg_puss"), TEXT("h_vegg_stein"), TEXT("h_etasje_tommer"), TEXT("h_etasje_puss"), TEXT("h_etasje_stein"), TEXT("h_rom_tommer"), TEXT("h_rom_puss"), TEXT("h_rom_stein"),
	TEXT("h_tak_rod"), TEXT("h_tak_bla"), TEXT("h_tak_gronn"), TEXT("h_tak_gul"), TEXT("h_tak_lilla"), TEXT("h_tak_rosa"), TEXT("h_romtak_rod"), TEXT("h_romtak_bla"), TEXT("h_romtak_gronn"), TEXT("h_romtak_gul"), TEXT("h_romtak_lilla"), TEXT("h_romtak_rosa"), TEXT("h_dor_gront"), TEXT("h_dor_rod"), TEXT("h_dor_gul"), TEXT("h_dor_lilla"),
	TEXT("h_pipe"), TEXT("h_vindu"), TEXT("h_vindu_l"), TEXT("h_lykt"), TEXT("h_lykt_l"), TEXT("h_blomster"), TEXT("h_vimpler"), TEXT("h_stillas"), TEXT("h_tak_sno"), TEXT("h_romtak_sno"), TEXT("h_vegg_sno"), TEXT("h_rom_sno"), TEXT("h_pipe_k"), TEXT("h_vegg_k"), TEXT("h_etasje_k"), TEXT("h_tak_k"), TEXT("h_rom_k"), TEXT("h_romtak_k"),
	TEXT("h_slitt_mose"), TEXT("h_slitt_tegl"), TEXT("h_slitt_lapp"), TEXT("h_slitt_sprekk"), TEXT("h_slitt_hull"), TEXT("h_slitt_skodde"), TEXT("hus_sot1"), TEXT("hus_sot2"), TEXT("ild_s0"), TEXT("ild_s1"), TEXT("ild_s2"), TEXT("ild_m0"), TEXT("ild_m1"), TEXT("ild_m2"), TEXT("ild_l0"), TEXT("ild_l1"), TEXT("ild_l2"), TEXT("royk0"), TEXT("royk1"), TEXT("royk2"), TEXT("hus_brutt")};
static_assert(UE_ARRAY_COUNT(Navn) == ANTALL);
constexpr double STR = 1.12, LOFT = 46.0; // samme størrelse som HS i Spill.h, og så mye høyere taket står med en etasje til
double Opp(double V, double Fra, double Til) { return FMath::Clamp((V - Fra) / (Til - Fra), 0.0, 1.0); }
// Ilden i hvert trinn: størrelse, sted fra fotpunktet, og om den følger taket opp når huset har en etasje til
struct FIld { int32 Trinn, Str; double X, Y; bool bTak; };
constexpr FIld Ild[] = {{1, 0, -39, -24, false}, {1, 0, -20, -80, true}, {2, 1, -39, -24, false}, {2, 0, 40, -24, false}, {2, 1, -14, -84, true}, {3, 2, -20, -76, true}, {3, 1, 36, -86, true}, {3, 1, -39, -22, false}, {3, 1, 40, -22, false}, {3, 0, 2, -8, false}};
}

FHusbilde::FValg FHusbilde::Eget(int32 Id)
{
	const uint8 Tak[] = {0, 0, 0, 1, 2, 3}; FValg V; V.Tak = Tak[static_cast<int32>(Slump(Id, 201) * 6)]; V.Dor = static_cast<uint8>(Slump(Id, 202) * DORER); V.bBlomster = Slump(Id, 203) < 0.3; V.bSpeil = Slump(Id, 204) < 0.5; return V;
}

void FHusbilde::Tegn(UPensel& P, const FValg& V, const FNaa& N)
{
	using namespace husbilde;
	if (Bilder.IsEmpty()) for (const TCHAR* T : Navn) { Bilder.Add(P.Finn(FString(T))); Vinter.Add(P.Finn(FString(T), true)); }
	const bool bV = N.Sno > 0.15 + 0.7 * Slump(N.Id, 9); const double SnoA = Opp(N.Sno, 0.15, 0.85), Gjort = FMath::Clamp(N.Gjort, 0.0, 1.0), Slitt = FMath::Clamp(N.Arbeid == EArbeid::Reparasjon ? N.Slitasje * (1.0 - Gjort) : N.Slitasje, 0.0, 100.0);
	const FLinearColor Tone = Gang(N.Lys, FMath::Lerp(FLinearColor::White, FLinearColor(0.82f, 0.80f, 0.79f), static_cast<float>(Slitt / 100.0))), Skinn = Klar(FMath::Lerp(N.Lys, FLinearColor::White, 0.75f), N.Lys.A);
	bool bSnu = V.bSpeil; const auto Del = [&](int32 Bilde, double X = 0.0, double Y = 0.0, bool bSpeil = false, double Dekning = 1.0, double Fra = 0.0, const FLinearColor* Farget = nullptr)
	{
		if (Dekning < 0.02 || Fra > 0.98) return; if (bSnu) { X = -X; bSpeil = !bSpeil; } FStil K; K.Skala = FVector2D(STR, STR); K.bSpeil = bSpeil; K.Topp = static_cast<float>(Fra); K.Tone = Farget ? *Farget : Tone; K.Tone.A *= static_cast<float>(Dekning); P.Figur(bV ? Vinter[Bilde] : Bilder[Bilde], N.Fot + FVector2D(X, Y) * STR, K);
	};
	// Hvert vindu tennes og slukkes til sin egen tid. Det mørke glasset ligger under mens lyset kommer
	int32 Nr = 0; const auto Vindu = [&](double X, double Y, bool bSpeil = false)
	{
		const double Lyst = N.bVarmt ? FMath::Max(Opp(N.Klokke, 1120.0 + 110.0 * Slump(N.Id, 210 + Nr), 1160.0 + 110.0 * Slump(N.Id, 210 + Nr)) * (1.0 - Opp(N.Klokke, 1450.0 + 230.0 * Slump(N.Id, 220 + Nr), 1465.0 + 230.0 * Slump(N.Id, 220 + Nr))), 1.0 - Opp(N.Klokke, 20.0 + 60.0 * Slump(N.Id, 230 + Nr), 60.0 + 60.0 * Slump(N.Id, 230 + Nr))) : 0.0;
		++Nr; if (Lyst < 0.98) Del(VINDU, X, Y, bSpeil); Del(LYSVINDU, X, Y, bSpeil, Lyst, 0.0, &Skinn);
	};
	const bool bNyEtasje = N.Arbeid == EArbeid::Etasje && !V.bEtasje, bNyeVegger = N.Arbeid == EArbeid::Vegger; const double Etasje = V.bEtasje ? 1.0 : bNyEtasje ? Gjort : 0.0, E = -LOFT * Etasje; // taket løftes mens den nye etasjen bygges
	struct FSide { bool bSpeil, bHar, bNy; }; const FSide Sider[] = {{true, V.bVenstre, !V.bVenstre && N.Arbeid == EArbeid::Venstre}, {false, V.bHoyre, !V.bHoyre && N.Arbeid == EArbeid::Hoyre}};

	if (N.bValgt)
	{
		FLinearColor Hvit = FLinearColor::White; Hvit.A = N.Lys.A; for (const FVector2D& D : {FVector2D(-2, 0), FVector2D(2, 0), FVector2D(0, -2), FVector2D(0, 2)})
		{
			const auto Kant = [&](int32 I, double Y, bool bSpeil = false) { Del(KANT + I, D.X, D.Y + Y, bSpeil, 1.0, 0.0, &Hvit); };
			Kant(0, E); Kant(1, 0); if (V.bEtasje) Kant(2, 0); Kant(3, E); bSnu = false; for (const FSide& S : Sider) if (S.bHar) { Kant(4, 0, S.bSpeil); Kant(5, 0, S.bSpeil); } bSnu = V.bSpeil;
		}
	}
	// røyken stiger bak taket og driver med vinden
	if (N.bVarmt && !N.bGrovt && !N.Brann && (N.Sno > 0.3 || N.Klokke > 1130.0 || N.Klokke < 160.0)) for (int32 I = 0; I < 3; ++I)
	{
		const double A = FMath::Frac(N.Tid * 0.16 + I / 3.0 + Slump(N.Id, 240)); FStil K; K.Skala = FVector2D(0.35 + 0.6 * A, 0.35 + 0.6 * A); K.Tone = Gang(N.Lys, FLinearColor(1.0f, 1.0f, 1.06f, static_cast<float>(0.5 * FMath::Min(1.0, A * 6.0) * (1.0 - A)))); P.Figur(Bilder[ROYK + I], N.Fot + FVector2D((V.bSpeil ? -37.0 : 37.0) + 22.0 * A * A + 3.0 * FMath::Sin(N.Tid + I * 2), -142.0 + E - 52.0 * A) * STR, K);
	}
	Del(PIPE, 0, E); bSnu = false;
	for (const FSide& S : Sider) if (S.bHar || S.bNy)
	{
		// et nytt rom reiser seg: først veggen, så taket, og vinduet til slutt
		const double Mur = S.bNy ? Opp(Gjort, 0.0, 0.55) : 1.0, Tekke = S.bNy ? Opp(Gjort, 0.55, 0.95) : 1.0, Snoen = S.bNy ? 0.0 : SnoA; Del(ROM + V.Vegg, 0, 0, S.bSpeil, 1.0, 1.0 - Mur); if (bNyeVegger) Del(ROM + N.NyVegg, 0, 0, S.bSpeil, 1.0, 1.0 - Gjort);
		Del(ROMSNO, 0, 0, S.bSpeil, Snoen); if (Mur >= 1.0) Vindu(S.bSpeil ? -99 : 99, -16, S.bSpeil); Del(ROMTAK + V.Tak, 0, 0, S.bSpeil, 1.0, 1.0 - Tekke); Del(ROMTAKSNO, 0, 0, S.bSpeil, Snoen);
	}
	Nr = 2; bSnu = V.bSpeil; Del(VEGG + V.Vegg); if (bNyeVegger) Del(VEGG + N.NyVegg, 0, 0, false, 1.0, 1.0 - Gjort); Del(VEGGSNO, 0, 0, false, SnoA); Del(DOR + V.Dor); if (N.bBrutt) Del(BRUTT); Vindu(-39, -18); Vindu(40, -18);
	if (Etasje > 0.0) { Del(ETASJE + V.Vegg, 0, 0, false, 1.0, V.bEtasje ? 0.0 : 0.85 * (1.0 - Etasje)); if (bNyeVegger) Del(ETASJE + N.NyVegg, 0, 0, false, 1.0, 1.0 - Gjort); if (Etasje > 0.92) for (const double X : {-38.0, 0.0, 38.0}) Vindu(X, -71); }
	if (Slitt >= 40.0) Del(SLITT + 3, -20, -40); if (Slitt >= 75.0) Del(SLITT + 5, 40, -32);
	if (V.bLykt && !N.bGrovt) { const bool bTent = N.bVarmt && (N.Klokke > 1150.0 || N.Klokke < 60.0); Del(bTent ? LYSLYKT : LYKT, 0, 0, false, 1.0, 0.0, bTent ? &Skinn : nullptr); }
	if (V.bBlomster) { Del(BLOMSTER); if (V.bEtasje) Del(BLOMSTER, 0, E); }
	Del(HTAK + V.Tak, 0, E);
	if (Slitt >= 20.0) { Del(SLITT, -26, -79 + E); Del(SLITT + 1, 18, -104 + E); } if (Slitt >= 40.0) Del(SLITT + 2, -30, -104 + E); if (Slitt >= 75.0) Del(SLITT + 4, 32, -84 + E);
	Del(TAKSNO, 0, E, false, SnoA * (N.Brann > 1 ? 0.0 : 1.0)); if (V.bVimpler && !N.bGrovt) Del(VIMPLER, 0, E);
	bSnu = false; if (N.Arbeid == EArbeid::Venstre || N.Arbeid == EArbeid::Hoyre) Del(STILLAS, N.Arbeid == EArbeid::Hoyre ? 92 : -92, 2, N.Arbeid == EArbeid::Venstre); else if (N.Arbeid != EArbeid::Ingen) { const bool bTilVenstre = Slump(N.Id, 241) < 0.5; Del(STILLAS, bTilVenstre ? -40 : 40, 2, bTilVenstre); if (bNyEtasje || V.bEtasje) Del(STILLAS, bTilVenstre ? -40 : 40, -60, bTilVenstre); } // på den ene siden, så huset synes
	if (N.Brann <= 0) return;

	// brannen: sot, så ild som er like lys om natten, og mørk røyk over
	bSnu = V.bSpeil; const FLinearColor Glo(1.0f, 1.0f, 1.0f, N.Lys.A); if (N.Brann > 1) Del(SOT, 0, 0); if (N.Brann > 2) Del(SOT + 1, 0, E);
	for (int32 I = 0; I < static_cast<int32>(UE_ARRAY_COUNT(Ild)); ++I) if (Ild[I].Trinn == N.Brann) Del(ILD + Ild[I].Str * 3 + (static_cast<int32>(N.Tid * 9.0 + I * 1.7 + N.Id) % 3), Ild[I].X, Ild[I].Y + (Ild[I].bTak ? E : 0.0), (I & 1) != 0, 1.0, 0.0, &Glo);
	for (int32 I = 0; I < N.Brann * 3; ++I) { const double A = FMath::Frac(N.Tid * 0.3 + I * 0.37); FStil K; K.Skala = FVector2D(0.5 + 1.1 * A, 0.5 + 1.1 * A); K.Tone = Gang(N.Lys, FLinearColor(0.6f, 0.56f, 0.6f, static_cast<float>(0.7 * FMath::Min(1.0, A * 5.0) * (1.0 - A)))); P.Figur(Bilder[ROYK + I % 3], N.Fot + FVector2D((N.Brann > 1 ? (I % 3 - 1) * 30.0 : -20.0 + (I % 3 - 1) * 8.0) + 26.0 * A, -112.0 + E - 80.0 * A) * STR, K); }
}
