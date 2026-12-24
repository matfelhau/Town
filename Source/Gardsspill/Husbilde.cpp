#include "Husbilde.h"
#include "Tegnehjelp.h"

using namespace tegning;

namespace husbilde
{
enum EDel : int32 { VEGG, ETASJE = VEGG + 3, ROM = ETASJE + 3, HTAK = ROM + 3, ROMTAK = HTAK + 6, DOR = ROMTAK + 6, PIPE = DOR + 4, VINDU, LYSVINDU, LYKT, LYSLYKT, BLOMSTER, VIMPLER, STILLAS, TAKSNO, ROMTAKSNO, VEGGSNO, ROMSNO, KANT, SLITT = KANT + 6, SOT = SLITT + 6, ILD = SOT + 2, ROYK = ILD + 9, BRUTT = ROYK + 3, GARDIN, SMAAVINDU, GLOD, SNO, PIPEROYK = SNO + 10, FAST = PIPEROYK + 6,
	KLEDD = FAST, TEKT = KLEDD + 10 * 7, BUE = TEKT + 10 * 9, PIPER = BUE + 7, SKODDER = PIPER + 8, TING = SKODDER + 4, SKJAER = TING + 10, SILHUETT = SKJAER + 12, TRAPP = SILHUETT + 9, DORTAK = TRAPP + 3, LEM = DORTAK + 2, ANTALL };
const TCHAR* const Navn[] = {TEXT("h_vegg_tommer"), TEXT("h_vegg_puss"), TEXT("h_vegg_stein"), TEXT("h_etasje_tommer"), TEXT("h_etasje_puss"), TEXT("h_etasje_stein"), TEXT("h_rom_tommer"), TEXT("h_rom_puss"), TEXT("h_rom_stein"),
	TEXT("h_tak_rod"), TEXT("h_tak_bla"), TEXT("h_tak_gronn"), TEXT("h_tak_gul"), TEXT("h_tak_lilla"), TEXT("h_tak_rosa"), TEXT("h_romtak_rod"), TEXT("h_romtak_bla"), TEXT("h_romtak_gronn"), TEXT("h_romtak_gul"), TEXT("h_romtak_lilla"), TEXT("h_romtak_rosa"), TEXT("h_dor_gront"), TEXT("h_dor_rod"), TEXT("h_dor_gul"), TEXT("h_dor_lilla"),
	TEXT("h_pipe"), TEXT("h_vindu"), TEXT("h_vindu_l"), TEXT("h_lykt"), TEXT("h_lykt_l"), TEXT("h_blomster"), TEXT("h_vimpler"), TEXT("h_stillas"), TEXT("h_tak_sno"), TEXT("h_romtak_sno"), TEXT("h_vegg_sno"), TEXT("h_rom_sno"), TEXT("h_pipe_k"), TEXT("h_vegg_k"), TEXT("h_etasje_k"), TEXT("h_tak_k"), TEXT("h_rom_k"), TEXT("h_romtak_k"),
	TEXT("h_slitt_mose"), TEXT("h_slitt_tegl"), TEXT("h_slitt_lapp"), TEXT("h_slitt_sprekk"), TEXT("h_slitt_hull"), TEXT("h_slitt_skodde"), TEXT("hus_sot1"), TEXT("hus_sot2"), TEXT("ild_s0"), TEXT("ild_s1"), TEXT("ild_s2"), TEXT("ild_m0"), TEXT("ild_m1"), TEXT("ild_m2"), TEXT("ild_l0"), TEXT("ild_l1"), TEXT("ild_l2"), TEXT("royk0"), TEXT("royk1"), TEXT("royk2"), TEXT("hus_brutt"), TEXT("d_vindu"), TEXT("d_smaa"), TEXT("glod"),
	TEXT("t_bred_sno"), TEXT("t_gavl_sno"), TEXT("t_vinkel_sno"), TEXT("t_knekk_sno"), TEXT("t_spiss_sno"), TEXT("t_vinkel_f_sno"), TEXT("t_romgavl_sno"), TEXT("t_spir_sno"), TEXT("t_sval_sno"), TEXT("h_vegg_sno"), TEXT("piperoyk0"), TEXT("piperoyk1"), TEXT("piperoyk2"), TEXT("piperoyk3"), TEXT("piperoyk4"), TEXT("piperoyk5")};
static_assert(UE_ARRAY_COUNT(Navn) == FAST);
// Navnene på delene settes sammen av disse. bildenavn.js leser dem og sjekker alle kombinasjonene
const char* const Former[] = {"bred", "gavl", "vinkel", "knekk", "spiss"};
const char* const Kledninger[] = {"tommer", "panel_rod", "panel_hvit", "panel_oker", "panel_blaa", "panel_gronn", "puss", "bindverk", "stein", "tegl"};
const char* const Tekker[] = {"rod", "bla", "gronn", "gul", "lilla", "rosa", "spon", "skifer", "torv", "halm"};
const char* const Dorfarger[] = {"gront", "rod", "gul", "lilla", "bla", "hvit", "brun"};
const char* const Pipene[] = {"stein", "tegl", "bred", "kalk"};
const char* const Skoddene[] = {"gront", "rod", "bla", "hvit"};
const char* const Tingene[] = {"vedstabel", "tonne", "benk", "krukker", "bed", "kaalbed", "hagetroll", "hoggestabbe", "skinn", "buksbom"};
const char* const Trappene[] = {"planke", "helle", "hogd"};
const char* const Dortakene[] = {"spon", "by"};
enum EForm : int32 { BRED, GAVL, VINKEL, KNEKK, SPISS };
enum ESide : int32 { ROMMET, ROMGAVL, TAARN };
enum EFlate : int32 { HUSVEGG, HUSETASJE, HUSROM, HUSGAVL, HUSVINKEL, HUSROMGAVL, HUSTAARN };  // sju for hver kledning
enum ETak : int32 { FORAN = 5, TAKROM, TAKSPIR, TAKSVAL };                                     // ni for hver tekking, de fem formene først
constexpr int32 SPON = 6, SKIFER = 7, TORV = 8, HALM = 9, TOMMER = 0, STEINVEGG = 8, TEGLVEGG = 9;
// Der røyken kommer ut, hvor høyt mønet er, og de små vinduene i taket. De samme tallene som FORM i husformer.js
struct FForm { double PX, PY, Hoyde; int32 Smaa; double SX, SY; };
constexpr FForm Formene[] = {{37, -139, 138, 0, 0, 0}, {38, -136, 162, 1, 0, -84}, {37, -139, 138, 1, -42, -72}, {47, -145, 142, 2, -30, -72}, {42, -134, 168, 1, 0, -80}};
// Det som kler hver kledning, så ingenting skjærer seg. Pipe, skodder og ting ute, -1 er ingen
struct FKler { int32 Pipe[2], Skodder[3], Ting[3]; };
constexpr FKler Kler[] = {{{0, 0}, {-1, -1, 0}, {0, 1, 2}}, {{1, 3}, {3, 3, -1}, {3, 0, 4}}, {{1, 2}, {2, 0, -1}, {4, 2, 6}}, {{1, 2}, {0, 0, -1}, {4, 2, 3}}, {{1, 2}, {3, 3, -1}, {4, 6, 2}}, {{1, 2}, {3, -1, -1}, {5, 2, 4}}, {{3, 0}, {2, 0, -1}, {5, 3, 6}}, {{2, 1}, {1, -1, -1}, {3, 1, 5}}, {{0, 2}, {-1, -1, 0}, {1, 4, 0}}, {{2, 0}, {0, -1, -1}, {1, 4, 3}}};
template <class T, int32 N> const T& En(const T (&Liste)[N], double S) { return Liste[FMath::Clamp(static_cast<int32>(S * N), 0, N - 1)]; }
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

FHusbilde::FPreg FHusbilde::Preg(const FValg& V, int32 Id, int32 Trinn)
{
	using namespace husbilde; FPreg G; const auto S = [Id](int32 Nr) { return static_cast<double>(Slump(Id, 250 + Nr)); };
	G.Form = FMath::Min(4, static_cast<int32>(S(0) * 5.0)); const double K = S(1); G.Kledning = V.Vegg == 0 ? (K < 0.35 ? TOMMER : 1 + FMath::Min(4, static_cast<int32>((K - 0.35) / 0.65 * 5.0))) : V.Vegg == 1 ? 6 + (K < 0.5) : K < 0.6 ? STEINVEGG : TEGLVEGG;
	G.Tekke = V.Tak == 1 && S(2) < 0.5 ? SKIFER : V.Tak == 2 && S(2) < 0.5 ? TORV : V.Tak == 3 && S(2) < 0.6 ? HALM : V.Tak; const FKler& L = Kler[G.Kledning]; G.Pipe = En(L.Pipe, S(3)); G.Skodder = En(L.Skodder, S(4));
	const bool bEn = S(5) < 0.5; if (bEn || S(6) < 0.4) G.Ting[0] = En(L.Ting, S(7)); if (!bEn || S(6) < 0.4) G.Ting[1] = En(L.Ting, S(8)); if (G.Ting[0] == G.Ting[1]) G.Ting[1] = -1;
	if (Trinn == 0)
	{
		G.bLeir = true; constexpr int32 Ute[] = {0, 7, 8, 1}, Dekke[] = {HALM, TORV, SPON}; if (V.Vegg == 0) G.Kledning = TOMMER; G.Tekke = En(Dekke, S(2)); G.Pipe = 0; G.Skodder = -1; const int32 N = static_cast<int32>(S(7) * 4.0); G.Ting[0] = Ute[N]; G.Ting[1] = S(6) < 0.6 ? Ute[(N + 1 + static_cast<int32>(S(8) * 3.0)) % 4] : -1;
	}
	if (Trinn >= 0) { G.Trapp = FMath::Min(Trinn, 2); G.Dortak = Trinn < 2 || S(15) > 0.5 + 0.1 * Trinn ? -1 : Trinn == 3 && S(16) < 0.75; } // tak over de fleste dørene i en by, men ikke like
	if (Trinn > 2) G.Ting[S(14) < 0.5] = 9; // klipte trær på den ene siden
	for (int32 I = 0; I < 2; ++I) { const double Q = S(9 + I); G.Side[I] = V.Vegg == 2 && Q < 0.45 ? TAARN : G.Tekke > 5 || Q < 0.7 ? ROMGAVL : ROMMET; }
	G.bBue = V.Dor > 3 || S(11) < 0.4; G.bGardin = Trinn != 0 && S(12) < (Trinn > 1 ? 0.8 : 0.45); G.bSval = !V.bEtasje && (G.Form == BRED || G.Form == GAVL) && S(13) < 0.3; if (G.bSval) G.Dortak = -1; return G;
}
double FHusbilde::Hoyde(const FValg& V, int32 Id) { return husbilde::Formene[Preg(V, Id).Form].Hoyde + (V.bEtasje ? husbilde::LOFT : 0.0); }
const TCHAR* FHusbilde::Lager(int32 Id, int32 Trinn)
{
	const TCHAR* const Navn[] = {TEXT("lager_1"), TEXT("lager_1b"), TEXT("lager_1c"), TEXT("lager_2"), TEXT("lager_2b"), TEXT("lager_2c"), TEXT("lager_3"), TEXT("lager_3b"), TEXT("lager_3c")}; return Navn[(FMath::Clamp(Trinn, 1, 3) - 1) * 3 + FMath::Min(2, static_cast<int32>(Slump(Id, 270) * 3.0))];
}

// Alle bildene i samme rekkefølge som EDel
void FHusbilde::Hent(UPensel& P)
{
	using namespace husbilde; const auto Legg = [&](const FString& N) { Bilder.Add(P.Finn(N)); Vinter.Add(P.Finn(N, true)); }; const auto Ta = [&](std::initializer_list<const char*> Biter) { FString N; for (const char* B : Biter) N += UTF8_TO_TCHAR(B); Legg(N); };
	for (const TCHAR* T : Navn) Legg(FString(T));
	for (int32 I = 0; I < 10; ++I)
	{
		const char* const K = Kledninger[I]; const bool bGammel = I == TOMMER || I == 6 || I == STEINVEGG; const char* const F = bGammel ? "h_" : "v_"; // de tre første veggene ligger i husdeler.js
		Ta({F, bGammel ? "vegg_" : "", K}); Ta({F, "etasje_", K}); Ta({F, "rom_", K}); Ta({"v_gavl_", K}); Ta({"v_vinkel_", K}); Ta({"v_romgavl_", K}); Ta({"v_taarn_", I == TEGLVEGG ? K : Kledninger[STEINVEGG]}); // bare murhus har tårn
	}
	for (const char* K : Tekker) { for (const char* F : Former) Ta({"t_", F, "_", K}); Ta({"t_vinkel_", K, "_f"}); Ta({"t_romgavl_", K}); Ta({"t_spir_", K}); Ta({"t_sval_", K}); }
	for (const char* K : Dorfarger) Ta({"d_bue_", K}); for (const char* K : Pipene) { Ta({"p_", K}); Ta({"p_", K, "_k"}); } for (const char* K : Skoddene) Ta({"d_skodder_", K}); for (const char* K : Tingene) Ta({"u_", K});
	for (const char* K : {"h", "d", "s"}) for (const char* L : {"ild", "stearin"}) for (const char* I : {"0", "1"}) Ta({"d_", L, "_", K, I});
	for (const char* K : Former) Ta({"t_", K, "_k"}); for (const char* K : {"romgavl", "spir", "sval"}) Ta({"t_", K, "_k"}); Ta({"v_taarn_k"}); for (const char* K : Trappene) Ta({"d_trapp_", K}); for (const char* K : Dortakene) Ta({"d_tak_", K}); Ta({"d_lem"}); check(Bilder.Num() == ANTALL);
}

// Røyken stiger fra pipa, driver med vinden og løser seg opp. Den blir tynnere når ilden dør ut
void FHusbilde::Royken(UPensel& P, const FNaa& N, FVector2D Ut) const
{
	using namespace husbilde; if (N.Ild < 0.02) return; constexpr double LIV = 8.0; const int32 Dotter = N.bGrovt ? 8 : 16; const double Styrke = N.Ild * N.Lys.A;
	FStil G; G.Skala = FVector2D(0.42, 0.3); G.Tone = Farge(0xff9a3c, static_cast<float>((0.34 + 0.07 * FMath::Sin(N.Tid * 7.0 + N.Id)) * Styrke)); P.Figur(Bilder[GLOD], Ut, G);
	const double F = (N.Tid / LIV + Slump(N.Id, 240)) * Dotter, B = FMath::Frac(F); const int32 Forst = static_cast<int32>(F); const float Dempet = static_cast<float>(1.0 - 0.14 * FMath::Clamp(N.Sno, 0.0, 1.0)); const FLinearColor Lyset = Klar(FMath::Lerp(N.Lys, FLinearColor::White, 0.34f), 1.0f);
	for (int32 I = Dotter - 1; I >= 0; --I)
	{
		const int32 Nr = (Forst - I) & 0xffff; const double A = (I + B) / Dotter, R = Slump(Nr, N.Id + 7), Vind = 46.0 * FMath::Pow(A, 1.7) * (0.85 + 0.15 * FMath::Sin(N.Tid * 0.23)), Sk = (0.85 + 0.35 * R) * STR;
		const FVector2D D(Vind + FMath::Sin(N.Tid * 0.8 - A * 7.0 + N.Id) * 5.0 * A + (R - 0.5) * 20.0 * A, -96.0 * FMath::Pow(A, 0.8) + (Slump(Nr, N.Id + 9) - 0.5) * 9.0 * A);
		FStil K; K.Skala = FVector2D(Sk, Sk); K.bSpeil = R > 0.5; K.Tone = Gang(Lyset, FLinearColor(Dempet, Dempet, 0.35f * Dempet + 0.65f, static_cast<float>(0.8 * FMath::Min(1.0, A * 14.0) * FMath::Pow(1.0 - A, 1.15) * Styrke))); P.Figur(Bilder[PIPEROYK + FMath::Min(5, static_cast<int32>(A * 6.0))], Ut + D * STR, K);
	}
}

void FHusbilde::Tegn(UPensel& P, const FValg& V, const FNaa& N)
{
	using namespace husbilde; if (Bilder.IsEmpty()) Hent(P);
	const FPreg G = Preg(V, N.Id, N.Trinn); const FForm& F = Formene[G.Form]; const int32 Kledd = KLEDD + G.Kledning * 7, Tekt = TEKT + G.Tekke * 9; const FLinearColor Glo(1.0f, 1.0f, 1.0f, N.Lys.A);
	const bool bV = N.Sno > 0.15 + 0.7 * Slump(N.Id, 9); const double SnoA = Opp(N.Sno, 0.15, 0.85), Gjort = FMath::Clamp(N.Gjort, 0.0, 1.0), Slitt = FMath::Clamp(N.Arbeid == EArbeid::Reparasjon ? N.Slitasje * (1.0 - Gjort) : N.Slitasje, 0.0, 100.0);
	const FLinearColor Tone = Gang(N.Lys, FMath::Lerp(FLinearColor::White, FLinearColor(0.82f, 0.80f, 0.79f), static_cast<float>(Slitt / 100.0))), Skinn = Klar(FMath::Lerp(N.Lys, FLinearColor::White, 0.75f), N.Lys.A);
	bool bSnu = V.bSpeil; const auto Del = [&](int32 Bilde, double X = 0.0, double Y = 0.0, bool bSpeil = false, double Dekning = 1.0, double Fra = 0.0, const FLinearColor* Farget = nullptr)
	{
		if (Dekning < 0.02 || Fra > 0.98) return; if (bSnu) { X = -X; bSpeil = !bSpeil; } FStil K; K.Skala = FVector2D(STR, STR); K.bSpeil = bSpeil; K.Topp = static_cast<float>(Fra); K.Tone = Farget ? *Farget : Tone; K.Tone.A *= static_cast<float>(Dekning); P.Figur(bV ? Vinter[Bilde] : Bilder[Bilde], N.Fot + FVector2D(X, Y) * STR, K);
	};
	const bool bNyEtasje = N.Arbeid == EArbeid::Etasje && !V.bEtasje, bNyeVegger = N.Arbeid == EArbeid::Vegger; const double Etasje = V.bEtasje ? 1.0 : bNyEtasje ? Gjort : 0.0, E = -LOFT * Etasje; // taket løftes mens den nye etasjen bygges
	FValg Ny = V; Ny.Vegg = N.NyVegg; const int32 Nykledd = bNyeVegger ? KLEDD + Preg(Ny, N.Id, N.Trinn).Kledning * 7 : Kledd; const auto Mur = [&](int32 Flate, double X = 0.0, double Y = 0.0, bool bSpeil = false, double Fra = 0.0) { Del(Kledd + Flate, X, Y, bSpeil, 1.0, Fra); if (bNyeVegger) Del(Nykledd + Flate, X, Y, bSpeil, 1.0, 1.0 - Gjort); };
	struct FSide { bool bSpeil, bHar, bNy; int32 Slag; }; const FSide Sider[] = {{true, V.bVenstre, !V.bVenstre && N.Arbeid == EArbeid::Venstre, G.Side[0]}, {false, V.bHoyre, !V.bHoyre && N.Arbeid == EArbeid::Hoyre, G.Side[1]}};

	// Ilden skinner i rommet ved pipa, svakere i vinduet ved siden av, og uroer seg. Stearinlyset står i ett av de andre vinduene. Alle andre er mørke
	const double Skumring = FMath::Max(Opp(N.Klokke, 1100.0, 1230.0), 1.0 - Opp(N.Klokke, 20.0, 80.0)), Uro = 0.5 + 0.22 * FMath::Sin(N.Tid * 5.3 + N.Id * 2.1) + 0.17 * FMath::Sin(N.Tid * 8.9 + N.Id) + 0.11 * FMath::Sin(N.Tid * 17.0 + N.Id * 3.7), Flakk = 0.5 + 0.3 * FMath::Sin(N.Tid * 3.1 + N.Id * 1.7) + 0.2 * FMath::Sin(N.Tid * 11.0 + N.Id);
	const int32 Andre = (V.bVenstre && G.Side[0] != TAARN) + (V.bHoyre && G.Side[1] != TAARN) + (V.bEtasje ? 3 : 0), Lyset = Andre ? FMath::Min(Andre - 1, static_cast<int32>(Slump(N.Id, 265) * Andre)) : -1; int32 Nr = 0;
	const auto Skinne = [&](int32 Glass, int32 Lys, double X, double Y, bool bSpeil, double A) { A *= Skumring; Del(SKJAER + Glass * 4 + Lys, X, Y, bSpeil, A, 0.0, &Glo); if (A < 0.02 || N.bGrovt) return; FStil K; K.Skala = FVector2D(0.55, 0.5); K.Tone = Farge(0xff8a34, static_cast<float>(0.2 * A * N.Lys.A)); P.Figur(Bilder[GLOD], N.Fot + FVector2D(bSnu ? -X : X, Y - 18.0) * STR, K); };
	const auto Vindu = [&](double X, double Y, bool bSpeil = false, double Ilden = 0.0, bool bLyset = false)
	{
		const int32 Glass = G.bLeir ? 2 : G.bGardin; if (G.bLeir) Y -= 2.0; Del(G.bLeir ? SMAAVINDU : G.bGardin ? GARDIN : VINDU, X, Y, bSpeil); if (Ilden > 0.0) Skinne(Glass, Uro > 0.5, X, Y, bSpeil, N.Ild * Ilden * (0.72 + 0.28 * Uro)); if (bLyset) Skinne(Glass, 2 + (Flakk > 0.45), X, Y, bSpeil, N.Vaken * (0.82 + 0.18 * Flakk));
	};

	if (N.bValgt)
	{
		FLinearColor Hvit = FLinearColor::White; Hvit.A = N.Lys.A; for (const FVector2D& D : {FVector2D(-2, 0), FVector2D(2, 0), FVector2D(0, -2), FVector2D(0, 2)})
		{
			const auto Kant = [&](int32 I, double X, double Y, bool bSpeil = false) { Del(I, D.X + X, D.Y + Y, bSpeil, 1.0, 0.0, &Hvit); };
			Kant(PIPER + G.Pipe * 2 + 1, F.PX, F.PY + E); Kant(KANT + 1, 0, 0); if (V.bEtasje) Kant(KANT + 2, 0, 0); Kant(SILHUETT + G.Form, 0, E); if (G.bSval) Kant(SILHUETT + 7, 0, 0);
			bSnu = false; for (const FSide& S : Sider) if (S.bHar) { Kant(S.Slag == TAARN ? SILHUETT + 8 : KANT + 4, 0, 0, S.bSpeil); Kant(S.Slag == TAARN ? SILHUETT + 6 : S.Slag == ROMGAVL ? SILHUETT + 5 : KANT + 5, 0, 0, S.bSpeil); } bSnu = V.bSpeil;
		}
	}
	Del(PIPER + G.Pipe * 2, F.PX, F.PY + E); if (!N.Brann) Royken(P, N, N.Fot + FVector2D(V.bSpeil ? -F.PX : F.PX, F.PY + E - 6.0) * STR); bSnu = false;
	for (const FSide& S : Sider) if (S.bHar || S.bNy)
	{
		// et nytt rom reiser seg: først veggen, så taket, og vinduet til slutt
		const double Reist = S.bNy ? Opp(Gjort, 0.0, 0.55) : 1.0, Tekke = S.bNy ? Opp(Gjort, 0.55, 0.95) : 1.0, Snoen = S.bNy ? 0.0 : SnoA;
		if (S.Slag == TAARN) { Mur(HUSTAARN, 0, 0, S.bSpeil, 1.0 - Reist); if (Reist >= 1.0) for (const double Y : {-72.0, -24.0}) Del(SMAAVINDU, S.bSpeil ? -84 : 84, Y, S.bSpeil); Del(Tekt + TAKSPIR, 0, 0, S.bSpeil, 1.0, 1.0 - Tekke); Del(SNO + 7, 0, 0, S.bSpeil, Snoen); continue; }
		const bool bGavl = S.Slag == ROMGAVL; const double X = bGavl ? 92.0 : 99.0; Mur(HUSROM, 0, 0, S.bSpeil, 1.0 - Reist); Del(ROMSNO, 0, 0, S.bSpeil, Snoen); if (bGavl && Tekke > 0.0) Mur(HUSROMGAVL, 0, 0, S.bSpeil, 1.0 - Tekke);
		if (Reist >= 1.0) Vindu(S.bSpeil ? -X : X, -16, S.bSpeil, 0.0, S.bHar && Nr++ == Lyset); Del(bGavl ? Tekt + TAKROM : ROMTAK + V.Tak, 0, 0, S.bSpeil, 1.0, 1.0 - Tekke); Del(bGavl ? SNO + 6 : ROMTAKSNO, 0, 0, S.bSpeil, Snoen);
	}
	bSnu = V.bSpeil; Mur(HUSVEGG); Del(VEGGSNO, 0, 0, false, SnoA); Del(G.bLeir && !V.Dor ? LEM : G.bBue ? BUE + V.Dor : DOR + V.Dor); if (N.bBrutt) Del(BRUTT); if (G.Skodder >= 0) for (const double X : {-39.0, 40.0}) Del(SKODDER + G.Skodder, X, -18); Vindu(-39, -18, false, 0.5, Lyset < 0); Vindu(40, -18, false, 1.0);
	if (Etasje > 0.0) { Mur(HUSETASJE, 0, 0, false, V.bEtasje ? 0.0 : 0.85 * (1.0 - Etasje)); if (Etasje > 0.92) for (const double X : {-38.0, 0.0, 38.0}) Vindu(X, -71, false, 0.0, V.bEtasje && Nr++ == Lyset); }
	if (Slitt >= 40.0) Del(SLITT + 3, -20, -40); if (Slitt >= 75.0) Del(SLITT + 5, 40, -32);
	if (V.bLykt && !N.bGrovt) { const bool bTent = N.bBebodd && (N.Klokke > 1150.0 || N.Klokke < 60.0); Del(bTent ? LYSLYKT : LYKT, 0, 0, false, 1.0, 0.0, bTent ? &Skinn : nullptr); }
	if (V.bBlomster) { Del(BLOMSTER); if (V.bEtasje) Del(BLOMSTER, 0, E); }
	const double Tekket = SnoA * (N.Brann > 1 ? 0.0 : 1.0); if (G.Form == GAVL) Mur(HUSGAVL, 0, E); Del(Tekt + G.Form, 0, E);
	const double Smal = G.Form == GAVL || G.Form == SPISS ? 0.5 : 1.0; if (Slitt >= 20.0) { Del(SLITT, -26, -79 + E); Del(SLITT + 1, 18 * Smal, -104 + E); } if (Slitt >= 40.0) Del(SLITT + 2, -30 * Smal, -104 + E); if (Slitt >= 75.0) Del(SLITT + 4, 32, -84 + E);
	Del(SNO + G.Form, 0, E, false, Tekket); if (G.Form == VINKEL) { Mur(HUSVINKEL, 0, E); Del(Tekt + FORAN, 0, E); Del(SNO + 5, 0, E, false, Tekket); }
	for (int32 I = 0; I < F.Smaa; ++I) Del(SMAAVINDU, I ? -F.SX : F.SX, F.SY + E); if (V.bVimpler && !N.bGrovt) Del(VIMPLER, 0, E);
	if (G.bSval && !bNyEtasje) { Del(Tekt + TAKSVAL); Del(SNO + 8, 0, 0, false, SnoA); } if (G.Trapp >= 0) Del(TRAPP + G.Trapp); if (G.Dortak >= 0) Del(DORTAK + G.Dortak); if (!N.bGrovt) for (int32 I = 0; I < 2; ++I) if (G.Ting[I] >= 0) Del(TING + G.Ting[I], I ? 42 : -42, 5);
	bSnu = false; if (N.Arbeid == EArbeid::Venstre || N.Arbeid == EArbeid::Hoyre) Del(STILLAS, N.Arbeid == EArbeid::Hoyre ? 92 : -92, 2, N.Arbeid == EArbeid::Venstre); else if (N.Arbeid != EArbeid::Ingen) { const bool bTilVenstre = Slump(N.Id, 241) < 0.5; Del(STILLAS, bTilVenstre ? -40 : 40, 2, bTilVenstre); if (bNyEtasje || V.bEtasje) Del(STILLAS, bTilVenstre ? -40 : 40, -60, bTilVenstre); } // på den ene siden, så huset synes
	if (N.Brann <= 0) return;

	// brannen: sot, så ild som er like lys om natten, og mørk røyk over
	bSnu = V.bSpeil; if (N.Brann > 1) Del(SOT, 0, 0); if (N.Brann > 2 && (G.Form == BRED || G.Form == VINKEL)) Del(SOT + 1, 0, E); // sotet på taket har formen til det brede taket
	for (int32 I = 0; I < static_cast<int32>(UE_ARRAY_COUNT(Ild)); ++I) if (Ild[I].Trinn == N.Brann) Del(ILD + Ild[I].Str * 3 + (static_cast<int32>(N.Tid * 9.0 + I * 1.7 + N.Id) % 3), Ild[I].X, Ild[I].Y + (Ild[I].bTak ? E : 0.0), (I & 1) != 0, 1.0, 0.0, &Glo);
	for (int32 I = 0; I < N.Brann * 3; ++I) { const double A = FMath::Frac(N.Tid * 0.3 + I * 0.37); FStil K; K.Skala = FVector2D(0.5 + 1.1 * A, 0.5 + 1.1 * A); K.Tone = Gang(N.Lys, FLinearColor(0.6f, 0.56f, 0.6f, static_cast<float>(0.7 * FMath::Min(1.0, A * 5.0) * (1.0 - A)))); P.Figur(Bilder[ROYK + I % 3], N.Fot + FVector2D((N.Brann > 1 ? (I % 3 - 1) * 30.0 : -20.0 + (I % 3 - 1) * 8.0) + 26.0 * A, -112.0 + E - 80.0 * A) * STR, K); }
}
