#include "Krigsbilde.h"

#include "Pensel.h"

namespace krigsbilde
{
using namespace gard::herjing;
constexpr double RUTEN = 32.0, FOLK = 0.7, GANGE = 82.0; // R og FS i Spill.h. Piksler i sekundet, litt fortere enn reglene, så ingen henger etter
constexpr int32 FIENDE = 1 << 24; // de to sidene kan ha samme id
double Slump(int32 A, int32 B) { const double N = FMath::Sin(A * 127.1 + B * 311.7) * 43758.5453; return N - FMath::FloorToDouble(N); }
FLinearColor Gang(const FLinearColor& A, const FLinearColor& B) { return FLinearColor(A.R * B.R, A.G * B.G, A.B * B.B, A.A * B.A); }
FLinearColor Klar(float A) { return FLinearColor(1.0f, 1.0f, 1.0f, A); }
int32 Nokkel(const Kar& K) { return K.id + (K.angriper ? FIENDE : 0); }
bool Voksen(const Kar& K) { return K.rolle == Rolle::Vakt || K.rolle == Rolle::Voksen; }
bool Kjemper(const Kar& K) { return !K.nekter && (K.rolle == Rolle::Vakt || K.mot >= 55); } // som i Herjing: de som slåss når ingen har gitt ordre
const TCHAR* const FAKKEL[] = {TEXT("r_fakkel_1"), TEXT("r_fakkel_2")};
}
using namespace krigsbilde;

int32 FKrigsbilde::Brann(const Hus& H) { return !H.brenner ? 0 : H.brann < 200 ? 1 : H.brann < 500 ? 2 : 3; }

// inne i et hus, ute av kartet, eller et barn eller en gammel som er rammet
bool FKrigsbilde::Skjult(const Kar& K) { return K.stand == Stand::Ute || K.inne >= 0 || (!Voksen(K) && K.stand != Stand::Oppe); }

// en vakt om det finnes, ellers en voksen som ikke har begynt å slåss
int32 FKrigsbilde::Hornblaaser(const Slag& S)
{
	if (S.tikk > 45) return -1;
	const auto Dekker = [](const Kar& K, const auto& Bygg) { for (const auto& H : Bygg) if (K.x >= H.x - 1 && K.x <= H.x + H.b && K.y >= H.y - 2 && K.y < H.y + H.h) return true; return false; }; const auto Bak = [&](const Kar& K) { return Dekker(K, S.hus) || Dekker(K, S.lager); }; // helst en som synes
	int32 Best = -1; for (int32 I = 0; I < 2 && Best < 0; ++I) for (const Kar& K : S.folk) if ((I || !Bak(K)) && !K.angriper && Voksen(K) && !Skjult(K) && K.stand == Stand::Oppe && K.gjor != Gjor::Slaass) { if (K.rolle == Rolle::Vakt) return K.id; if (Best < 0) Best = K.id; }
	return Best;
}

// ------------------------------------------------ bevegelsene
void FKrigsbilde::Steg(const FNaa& N)
{
	if (!N.Slag) { Nullstill(); return; }
	const Slag& S = *N.Slag; if (S.tikk < Sistetikk) Nullstill(); // et annet slag, eller en lagring er lest inn
	const auto Ruten = [&](double X, double Y) { return FVector2D((X + N.Hjorne.X + 0.5) * RUTEN, (Y + N.Hjorne.Y + 0.85) * RUTEN); };
	bIld = false; Ild.Reset(); for (const Hus& H : S.hus) if (H.brenner) { bIld = true; Ild.Add({Ruten(H.x + H.b * 0.5 - 0.5, H.y + H.h * 0.5), 0.5 + 0.25 * Brann(H)}); }
	double Fiendene = 0.0; int32 Antallfiender = 0; for (const Kar& K : S.folk) if (K.angriper && K.stand == Stand::Oppe) { Fiendene += K.x; ++Antallfiender; }
	bool bFane = false; for (int32 I = 0; I < static_cast<int32>(S.folk.size()); ++I)
	{
		const Kar& K = S.folk[I]; const bool bNy = !Folk.Contains(Nokkel(K)); FVis& V = Folk.FindOrAdd(Nokkel(K)); V.Nr = I; const FVector2D Maal = Ruten(K.x, K.y) + FVector2D(Slump(K.id, 1) - 0.5, Slump(K.id, 2) - 0.5) * 9.0;
		V.bFane = K.angriper && K.vil == 0 && !bFane && K.stand == Stand::Oppe; bFane |= V.bFane;
		if (bNy) { V.Sted = Maal; V.Liv = K.liv; V.Vent = K.vent; V.Stand = K.stand; V.Falt = -9.0; V.bSpeil = K.x > S.B / 2; }
		if (!V.bSett || Skjult(K)) V.Sted = Maal; V.bSett = !Skjult(K); if (!V.bSett) { V.Stand = K.stand; V.bGaar = false; continue; }
		if (V.Stand != K.stand) { if (K.stand != Stand::Reddet) V.Falt = N.Tid; V.Stand = K.stand; }
		const FVector2D Vei = Maal - V.Sted; const double Langt = Vei.Size(), Fort = Langt > 44.0 ? Langt * 2.0 : GANGE * (K.liv < 50 || K.Baerer() > BAERER / 2 ? 0.55 : 1.0), Skritt = Fort * N.Dt; V.bGaar = K.stand == Stand::Oppe && Langt > 1.0 && N.Dt > 0.0;
		if (Langt <= Skritt) V.Sted = Maal; else V.Sted += Vei * (Skritt / Langt); V.Hopp += N.Dt * (Fort > GANGE * 0.7 ? 11.0 : 7.0) * (V.bGaar ? 1.0 : 0.0); if (V.bGaar && FMath::Abs(Vei.X) > 2.0) V.bSpeil = Vei.X < 0.0;
		if (K.stand != Stand::Oppe) continue;

		if (!K.angriper && !V.bGaar && Antallfiender && FMath::Abs(Fiendene / Antallfiender - K.x) > 2.0) V.bSpeil = Fiendene / Antallfiender < K.x; // de som står og venter, ser dit de kommer fra
		// den de slåss med, er den nærmeste voksne på den andre siden. Finnes ingen, vises ikke noe slag: da er det et barn eller en gammel, eller noen på vei
		const Kar* Mot = nullptr; int32 Naer = 3; if (K.gjor == Gjor::Slaass) for (const Kar& M : S.folk) if (M.angriper != K.angriper && Voksen(M) && M.stand != Stand::Ute && M.stand != Stand::Dod && M.inne < 0) if (const int32 D = FMath::Max(FMath::Abs(M.x - K.x), FMath::Abs(M.y - K.y)); D < Naer) { Naer = D; Mot = &M; }
		if (Mot && Mot->x != K.x) V.bSpeil = Mot->x < K.x; else if (K.gjor == Gjor::Tenner || K.gjor == Gjor::Bryter || K.gjor == Gjor::Slukker || K.gjor == Gjor::Plyndrer) // mot bygningen
		{
			double Best = 1e9, X = 0.0; const auto Prov = [&](const auto& H) { const double Mx = H.x + H.b * 0.5 - 0.5, D = FMath::Max(FMath::Abs(Mx - K.x) - H.b * 0.5, FMath::Abs(H.y + H.h * 0.5 - 0.5 - K.y) - H.h * 0.5); if (D < Best) { Best = D; X = Mx; } }; if (K.gjor == Gjor::Plyndrer) for (const Lager& H : S.lager) Prov(H); else for (const Hus& H : S.hus) if (H.brenner == (K.gjor == Gjor::Slukker)) Prov(H);
			if (FMath::Abs(X - K.x) > 0.6) V.bSpeil = X < K.x;
		}
		if (Mot && Naer <= 1 && K.vent > V.Vent + 3) V.Hogg = N.Tid; // et nytt slag: ventetiden er satt på nytt
		if (Voksen(K) && K.liv < V.Liv) { V.Rist = N.Tid + 0.12; if (!N.bGrovt) Stov.Add({V.Sted - FVector2D(0, 24), N.Tid + 0.12, 1}); }
		if (K.gjor == Gjor::Slukker && !N.bGrovt && FMath::Frac(N.Tid * 0.62 + Slump(K.id, 5)) < N.Dt * 0.62) Stov.Add({V.Sted + FVector2D(V.bSpeil ? -34.0 : 34.0, -38.0), N.Tid, 2});
		if (K.angriper && K.vil == 1 && !K.Baerer()) Ild.Add({V.Sted - FVector2D(0, 34), 0.28});
		V.Vent = K.vent; V.Liv = K.liv;
	}
	if (S.tikk != Sistetikk) for (const Hendelse& H : S.hendelser) if (H.slag == Hendelse::Brutt || H.slag == Hendelse::Gjennom || H.slag == Hendelse::Brent) for (int32 I = 0; I < (H.slag == Hendelse::Brent ? 9 : 4); ++I) Stov.Add({Ruten(H.x + (H.slag == Hendelse::Gjennom ? 0.0 : 1.0 + Slump(I, H.hvem) * 3.0), H.y + (H.slag == Hendelse::Gjennom ? 0.0 : 3.0)) - FVector2D(0, Slump(I, 7) * 24.0), N.Tid + I * 0.05, 0});
	Sistetikk = S.tikk; Stov.RemoveAll([&](const FStov& Q) { return N.Tid - Q.Fra > 0.9 || Q.Fra - N.Tid > 1.0; }); // det siste når klokka er stilt tilbake
	Hauger.Reset(); Haugstr.Reset(); for (const Haug& H : S.hauger) { int32 Antall = 0; for (const int G : H.gods) Antall += G; if (Antall > 0) { Hauger.Add(Ruten(H.x, H.y)); Haugstr.Add(Antall); } }
}

void FKrigsbilde::Samle(TFunctionRef<void(double, int32)> Legg) const
{
	for (const auto& [Nr, V] : Folk) if (V.bSett) Legg(V.Sted.Y, Nr);
	for (int32 I = 0; I < Hauger.Num(); ++I) Legg(Hauger[I].Y - 1.0, -1 - I);
}

void FKrigsbilde::Lamper(TArray<FLampe>& Ut) const { Ut.Append(Ild); }

void FKrigsbilde::Omriss(const FNaa& N, TFunctionRef<bool(FVector2D)> Bak) const
{
	if (!N.Slag) return; TArray<FVector2D> Vist1; // de som angriper, går foran, så man ser hvor de er
	for (const bool bFiende : {true, false}) for (const auto& [Nr, V] : Folk) if (V.bSett && V.Nr < static_cast<int32>(N.Slag->folk.size()))
	{
		const Kar& K = N.Slag->folk[V.Nr]; if (K.stand != Stand::Oppe || K.angriper != bFiende || !Bak(V.Sted)) continue;
		FStil S; S.bSpeil = V.bSpeil; S.Skala = FVector2D(FOLK, FOLK); S.Tone = UPensel::Farge(K.angriper != N.bUte ? 0xff6a50 : 0xfff6dc); { FStil I = S; I.Tone = FMath::Lerp(S.Tone, FLinearColor::White, 0.6f); I.Tone.A = 0.62f; N.P->Figur(N.P->Finn(TEXT("f_") + N.Figur(K)), V.Sted, I); } /* svakt gjennom taket, så det er en person og ikke bare streker */ if (Tett(Vist1, V.Sted)) continue; Vist1.Add(V.Sted); const FFigur& O = N.P->Finn(TEXT("f_") + N.Figur(K) + TEXT("_k")); for (const FVector2D& D : {FVector2D(-0.6, 0), FVector2D(0.6, 0), FVector2D(0, -0.6), FVector2D(0, 0.6)}) N.P->Figur(O, V.Sted + D, S);
	}
}

void FKrigsbilde::Tegn(const FNaa& N, int32 Nr)
{
	if (Nr < 0) { const int32 I = -1 - Nr; if (!Hauger.IsValidIndex(I)) return; FStil K; K.Tone = N.Lys(Hauger[I].X, Hauger[I].Y); K.Skala = FVector2D(0.8, 0.8); N.P->Figur(Haugstr[I] > 12 ? TEXT("haug1") : Haugstr[I] > 5 ? TEXT("haug0") : TEXT("bytte_sekk"), N.bVinter, Hauger[I], K); return; }
	if (const FVis* V = Folk.Find(Nr); V && N.Slag && V->Nr < static_cast<int32>(N.Slag->folk.size())) Person(N, *V, N.Slag->folk[V->Nr]);
}

// ------------------------------------------------ folkene
const TCHAR* FKrigsbilde::Vapenet(const FNaa& N, const FVis& V, const Kar& K, bool& bSkjold) const
{
	static const TCHAR* const DERES[] = {TEXT("r_sverd"), TEXT("r_stridsoks"), TEXT("r_sverd"), TEXT("r_spyd"), TEXT("r_klubbe")}; static const TCHAR* const VAARE[] = {TEXT("r_oks"), TEXT("r_klubbe"), TEXT("r_hammer"), TEXT("r_spade"), TEXT("r_stav"), TEXT("r_hakke")}; // de som bor der, griper det de har
	const double A = Slump(K.id, 3); bSkjold = false; if (!Voksen(K) || K.nekter || (N.Slag->ordre == Ordre::GiOpp && !K.angriper) || K.gjor == Gjor::Hjelper || K.gjor == Gjor::Berger || K.gjor == Gjor::Flykter || K.gjor == Gjor::Plyndrer) return nullptr; // de trenger hendene
	const bool bVakt = K.rolle == Rolle::Vakt; bSkjold = K.angriper ? K.vil == 0 && !V.bFane && A < 0.7 : bVakt;
	if (K.angriper ? K.Baerer() > 0 : !bVakt && K.gjor != Gjor::Slaass && !Kjemper(K)) { bSkjold = false; return nullptr; }
	if (K.angriper && K.vil == 1) return FAKKEL[static_cast<int32>(N.Tid * 8.0 + A * 9.0) % 2];
	if (V.bFane && K.gjor != Gjor::Slaass) return nullptr;
	if (N.Vapen) if (const TCHAR* Eget = N.Vapen(K)) return Eget;
	return K.angriper ? DERES[static_cast<int32>(A * UE_ARRAY_COUNT(DERES))] : bVakt ? TEXT("r_spyd") : VAARE[static_cast<int32>(A * UE_ARRAY_COUNT(VAARE))];
}

// såret: ligger på siden. Forbundet: på en båre. Død: under et teppe, til slaget er over
void FKrigsbilde::Liggende(const FNaa& N, const FVis& V, const Kar& K, const FLinearColor& L)
{
	const double Alder = N.Tid - V.Falt, Ned = FMath::Clamp(Alder / 0.35, 0.0, 1.0), Vei = V.bSpeil ? 1.0 : -1.0; FStil S; S.Tone = L; S.bSpeil = V.bSpeil; S.Skala = FVector2D(FOLK, FOLK);
	if (K.stand == Stand::Reddet) N.P->Figur(TEXT("baare"), V.Sted + FVector2D(0, 5), S);
	if (K.stand == Stand::Nede) S.Skala.X *= 1.0 + 0.02 * FMath::Sin(N.Tid * 2.2 + K.id); // puster
	S.Vinkel = Vei * 84.0 * Ned * Ned; N.P->Figur(*(TEXT("f_") + N.Figur(K) + TEXT("_b")), V.Sted + FVector2D(-Vei * 32.0 * Ned, -8.0 * Ned) * FOLK, S);
	if (K.stand != Stand::Dod || Alder < 0.9) return;
	FStil T; T.Tone = Gang(L, FLinearColor(0.62f, 0.64f, 0.72f, static_cast<float>(FMath::Min(1.0, (Alder - 0.9) * 2.0)))); T.bSpeil = !V.bSpeil; T.Skala = FVector2D(FOLK * 1.06, FOLK * 1.05); N.P->Figur(TEXT("sove_teppe"), V.Sted + FVector2D(Vei * 6.0, 0.0), T);
}

void FKrigsbilde::Person(const FNaa& N, const FVis& V, const Kar& K)
{
	const FVector2D Fot = V.Sted; FLinearColor L = FMath::Lerp(N.Lys(Fot.X, Fot.Y), FLinearColor::White, 0.18f); L.A = 1.0f;
	if (N.bUte ? !K.angriper && K.gjor == Gjor::Slaass : K.angriper && K.stand == Stand::Oppe) { FStil R; R.Skala = FVector2D(0.8, 0.46); R.Tone = FLinearColor(0.95f, 0.22f, 0.16f, 0.55f); N.P->Figur(TEXT("ring"), Fot, R); } // så man ser hvem som er hvem
	{ FStil Q; Q.Skala = FVector2D(0.6, 0.5); Q.Tone = Klar(0.4f); N.P->Figur(TEXT("skygge"), Fot, Q); }
	if (K.stand != Stand::Oppe) { Liggende(N, V, K, L); return; }

	const bool bRedd = K.gjor == Gjor::Flykter; const double Vei = V.bSpeil ? -1.0 : 1.0, T = N.Tid + K.id * 1.7; bool bSkjold = false; const TCHAR* Redskap = Vapenet(N, V, K, bSkjold);
	const TCHAR* E = FMath::Frac(T * 0.26) < 0.03 ? TEXT("_b") : TEXT(""); double Y = 0.0, Vinkel = 0.0, X = 0.0, Sving = Redskap ? -8.0 + 3.0 * FMath::Sin(T * 2.0) : 0.0; bool bHoyt = false;
	if (V.bGaar)
	{
		// lener seg fram og løper. Den som bærer, går tungt
		const int32 Takt = static_cast<int32>(V.Hopp / (UE_DOUBLE_PI * 0.5)) % 4; E = Takt == 0 ? TEXT("_1") : Takt == 2 ? TEXT("_2") : TEXT(""); Y = -FMath::Abs(FMath::Cos(V.Hopp - UE_DOUBLE_PI * 0.25)) * (K.Baerer() ? 1.6 : 3.2); Vinkel = Vei * (K.Baerer() ? -3.0 : bRedd ? 9.0 : 6.0) + FMath::Sin(V.Hopp) * 2.4;
		if (bRedd && FMath::Frac(T * 0.7) < 0.35) E = TEXT("_m"); // roper
	}
	else if (const double Q = (N.Tid - V.Hogg) / 0.42; Q >= 0.0 && Q < 1.0 && Voksen(K)) // løfter, slår og trekker seg tilbake
	{
		Sving = Q < 0.4 ? FMath::Lerp(-8.0, -62.0, Q / 0.4) : Q < 0.6 ? FMath::Lerp(-62.0, 74.0, (Q - 0.4) / 0.2) : FMath::Lerp(74.0, -8.0, (Q - 0.6) / 0.4); bHoyt = Q < 0.45; E = bHoyt ? TEXT("_o") : TEXT("_f"); X = Vei * 7.0 * FMath::Sin(Q * UE_DOUBLE_PI); Vinkel = Vei * (bHoyt ? -5.0 : 9.0);
	}
	else switch (K.gjor)
	{
	case Gjor::Slaass: E = TEXT("_f"); X = Vei * FMath::Sin(T * 5.0) * 1.2; Y = -FMath::Abs(FMath::Sin(T * 5.0)); break; // på tå, klar
	case Gjor::River: case Gjor::Bryter: { const double B = FMath::Frac(T * 1.5); Sving = B < 0.6 ? FMath::Lerp(40.0, -55.0, B / 0.6) : FMath::Lerp(-55.0, 60.0, FMath::Min(1.0, (B - 0.6) / 0.15)); bHoyt = Sving < -4.0; E = bHoyt ? TEXT("_o") : TEXT("_f"); Vinkel = Vei * Sving * 0.13; break; }
	case Gjor::Tenner: E = TEXT("_f"); Sving = 38.0 + 10.0 * FMath::Sin(T * 3.0); Vinkel = Vei * 6.0; break; // holder fakkelen inn mot veggen
	case Gjor::Plyndrer: E = FMath::Frac(T * 1.4) < 0.5 ? TEXT("_f") : TEXT(""); Vinkel = Vei * (6.0 + 5.0 * FMath::Sin(T * 8.8)); break; // roter i varene
	case Gjor::Hjelper: E = TEXT("_s"); Vinkel = Vei * (7.0 + 3.0 * FMath::Sin(T * 4.0)); break;
	case Gjor::Berger: E = FMath::Frac(T * 0.8) < 0.5 ? TEXT("_m") : TEXT("_f"); break;
	case Gjor::Flykter: E = FMath::Frac(T * 0.9) < 0.5 ? TEXT("_m") : TEXT("_b"); Vinkel = FMath::Sin(N.Tid * 32.0 + K.id) * 1.2; break;
	default: if (Redskap || V.bFane) E = TEXT("_f"); break; // holder det foran seg
	}
	const bool bHorn = !K.angriper && Hornblaaser(*N.Slag) == K.id; if (bHorn) { Redskap = nullptr; bSkjold = false; if (!V.bGaar) { E = TEXT("_o"); Vinkel = Vei * -4.0; Y = 0.0; } }
	const bool bBotte = !K.angriper && Voksen(K) && !bHorn && (K.gjor == Gjor::Slukker || (K.gjor == Gjor::Gaar && !Redskap && bIld)); double Botte = 0.0; if (bBotte) { Redskap = nullptr; bSkjold = false; Botte = K.gjor == Gjor::Slukker ? FMath::Frac(N.Tid * 0.62 + Slump(K.id, 5)) : 0.5; E = K.gjor == Gjor::Slukker ? Botte < 0.16 || Botte > 0.85 ? TEXT("_o") : TEXT("_f") : E; }
	if (const double Q = (N.Tid - V.Rist) / 0.25; Q >= 0.0 && Q < 1.0) { X -= Vei * 6.0 * FMath::Sin(Q * UE_DOUBLE_PI); Vinkel -= Vei * 9.0 * (1.0 - Q); L = FMath::Lerp(L, FLinearColor::White, static_cast<float>(0.6 * (1.0 - Q))); }
	const FVector2D Her = Fot + FVector2D(X, Y * FOLK); const auto Ting = [&](const TCHAR* Navn, FVector2D D, double Skala, double Vri = 0.0, const FLinearColor* Tone = nullptr) { FStil S; S.Tone = Tone ? *Tone : L; S.Skala = FVector2D(Skala, Skala); S.bSpeil = V.bSpeil; S.Vinkel = Vei * Vri; N.P->Figur(Navn, Her + FVector2D(Vei * D.X, D.Y) * FOLK, S); };

	// bak kroppen: fanen, og det tunge tyvegodset over skulderen
	const int32 Last = K.Baerer(); const bool bSekk = Last > 0 && Slump(K.id, 4) < 0.6;
	if (V.bFane && !Redskap) { const FLinearColor F = Gang(L, N.bUte ? N.Vaar : N.Deres); Ting(TEXT("fane_stang"), FVector2D(17, -14), FOLK); Ting(FMath::Frac(N.Tid * 1.6) < 0.5 ? TEXT("fane_duk_1") : TEXT("fane_duk_2"), FVector2D(17, -78), FOLK, 0.0, &F); }
	if (Redskap && K.angriper && K.vil == 1) { const FLinearColor Glo(1.0f, 0.6f, 0.24f, 0.3f); Ting(TEXT("glod"), FVector2D(26, -58), FOLK * 1.2, 0.0, &Glo); }
	if (bSekk) Ting(TEXT("bytte_sekk"), FVector2D(-15, -20 + Y), FOLK * (Last > BAERER / 2 ? 1.0 : 0.8), -14.0);
	{ FStil S; S.Tone = L; S.bSpeil = V.bSpeil; S.Vinkel = Vinkel; S.Skala = FVector2D(FOLK, FOLK) * (1.0 + 0.01 * FMath::Sin(N.Tid * 2.4 + K.id)); N.P->Figur(*(TEXT("f_") + N.Figur(K) + E), Her, S); }
	// foran: skjoldet på den andre armen, våpenet i hånden, kisten eller bøtta
	if (bSkjold) { const FLinearColor F = Gang(L, K.angriper != N.bUte ? N.Deres : N.Vaar); const FVector2D D(K.gjor == Gjor::Slaass ? 10 : -13, -25); Ting(TEXT("skjold"), D, FOLK * 0.86); Ting(TEXT("skjold_farge"), D, FOLK * 0.86, 0.0, &F); }
	if (Redskap)
	{
		const FVector2D Haand = bHoyt ? FVector2D(16, -47) : V.bGaar ? FVector2D(15, -23) : FVector2D(20, -28); const bool bFakkel = K.angriper && K.vil == 1; const FLinearColor Lyst = Klar(1.0f);
		Ting(Redskap, Haand, FOLK * 1.05, Sving, bFakkel ? &Lyst : nullptr);
	}
	if (bHorn) // hornet mot munnen, og tonen som brer seg ut
	{
		Ting(TEXT("r_horn"), FVector2D(9, -41), FOLK * 0.95, -14.0);
		if (!N.bGrovt) for (int32 I = 0; I < 3; ++I) { const double A = FMath::Frac(N.Tid * 1.1 + I / 3.0); FStil S; S.Skala = FVector2D(0.1 + 0.3 * A, 0.16 + 0.5 * A); S.Tone = FLinearColor(1.0f, 0.93f, 0.7f, static_cast<float>(0.75 * (1.0 - A))); N.P->Figur(TEXT("ring"), Her + FVector2D(Vei * (24.0 + 30.0 * A), -50.0 - 8.0 * A) * FOLK, S); }
	}
	if (Last > 0 && !bSekk) Ting(Slump(K.id, 4) < 0.85 ? TEXT("bytte_kiste") : TEXT("bytte_tonne"), FVector2D(9, -13 + Y), FOLK * 0.9);
	if (bBotte) { const bool bKast = K.gjor == Gjor::Slukker && Botte < 0.35; Ting(bKast ? TEXT("botte") : TEXT("botte_full"), bKast ? FVector2D(20, -34) : FVector2D(19, -16), FOLK, bKast ? 70.0 : 0.0); if (bKast) { const FLinearColor Vann = Gang(L, Klar(static_cast<float>(1.0 - Botte / 0.35))); Ting(Botte < 0.14 ? TEXT("skvett0") : TEXT("skvett1"), FVector2D(28.0 + Botte * 60.0, -42.0), FOLK * 1.2, 0.0, &Vann); } }
	if (!K.angriper && N.Slag->ordre == Ordre::GiOpp && N.Slag->alarm && Voksen(K) && K.id % 3 == 0) Ting(FMath::Frac(N.Tid * 1.3) < 0.5 ? TEXT("flagg_hvitt_1") : TEXT("flagg_hvitt_2"), FVector2D(20, -18), FOLK * 0.8);
}

void FKrigsbilde::Over(const FNaa& N) const
{
	if (!N.Slag) return;
	for (const FStov& Q : Stov)
	{
		const double A = (N.Tid - Q.Fra) / (Q.Slag == 1 ? 0.3 : 0.8); if (A < 0.0 || A >= 1.0) continue; const FLinearColor L = N.Lys(Q.Sted.X, Q.Sted.Y); FStil S; S.Tone = Gang(Q.Slag == 1 ? FLinearColor(1.0f, 0.93f, 0.7f) : Q.Slag == 2 ? L : Gang(L, FLinearColor(0.8f, 0.72f, 0.62f)), Klar(static_cast<float>((1.0 - A) * 0.8)));
		if (Q.Slag == 1) for (int32 I = 0; I < 3; ++I) { S.Skala = FVector2D(0.22, 0.22) * (1.2 - A); N.P->Figur(TEXT("poff"), Q.Sted + FVector2D((I - 1) * 13.0 * A, -9.0 * A + (I == 1 ? -8.0 * A : 5.0 * A)), S); } else { S.Skala = FVector2D(1, 1) * (0.5 + A * 0.9); N.P->Figur(TEXT("poff"), Q.Sted - FVector2D(0, A * (Q.Slag == 2 ? 26.0 : 10.0)), S); }
	}
	for (const auto& [Nr, V] : Folk) if (V.bSett && V.Nr < static_cast<int32>(N.Slag->folk.size()))
	{
		const Kar& K = N.Slag->folk[V.Nr]; const FVector2D Topp = V.Sted - FVector2D(0, 58); FStil S;
		if (K.stand == Stand::Nede) { S.Skala = FVector2D(1, 1) * (0.72 + 0.08 * FMath::Sin(N.Tid * 5.0)); N.P->Figur(TEXT("m_hjelper"), V.Sted - FVector2D(0, 28), S); N.P->Flate(V.Sted + FVector2D(-10, -19), FVector2D(20, 3), FLinearColor(0.05f, 0.05f, 0.1f, 0.8f)); N.P->Flate(V.Sted + FVector2D(-9, -18), FVector2D(18.0 * FMath::Clamp(1.0 - static_cast<double>(K.nede) / BLOR, 0.0, 1.0), 1), UPensel::Farge(0xffd65a)); } // så lenge er det ennå håp
		else if (K.stand == Stand::Oppe && Voksen(K) && K.liv < 100 && !N.bGrovt) { N.P->Flate(Topp + FVector2D(-9, 0), FVector2D(18, 3), FLinearColor(0.05f, 0.05f, 0.1f, 0.7f)); N.P->Flate(Topp + FVector2D(-8, 1), FVector2D(16.0 * FMath::Max(0, K.liv) / 100.0, 1), UPensel::Farge(K.angriper ? 0xff6a50 : 0x8fe07a)); }
		if (K.stand == Stand::Oppe && N.bGrovt) if (const TCHAR* M = K.gjor == Gjor::Slaass ? TEXT("m_slaass") : K.gjor == Gjor::Tenner ? TEXT("m_tenner") : K.gjor == Gjor::Bryter ? TEXT("m_bryter") : K.gjor == Gjor::River ? TEXT("m_river") : K.gjor == Gjor::Plyndrer ? TEXT("m_plyndrer") : K.gjor == Gjor::Slukker ? TEXT("m_slukker") : nullptr) { S.Skala = FVector2D(1.3, 1.3); N.P->Figur(M, Topp, S); } // langt unna synes ikke våpnene, så et merke sier hva de gjør
	}
}
