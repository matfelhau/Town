#include "Dagligbilde.h"

namespace dagligbilde
{
using namespace gard; using behov::Sted; using Trang = behov::Slag; using EGjor = FDagligbilde::EGjor;
constexpr double RUTEN = 32.0, FOLK = 0.7, VARER_I = 5.0; // R og FS i Spill.h, og sekunder et møte vises etter at det skjedde
double Slump(int32 A, int32 B) { const double N = FMath::Sin(A * 127.1 + B * 311.7) * 43758.5453; return N - FMath::FloorToDouble(N); }
FLinearColor Gang(const FLinearColor& A, const FLinearColor& B) { return FLinearColor(A.R * B.R, A.G * B.G, A.B * B.B, A.A * B.A); }
FLinearColor Klar(float A) { return FLinearColor(1.0f, 1.0f, 1.0f, A); }
const TCHAR* const MAT[] = {nullptr, nullptr, TEXT("i_2"), TEXT("i_3"), TEXT("i_4")}; // samme rekkefølge som Vare
const TCHAR* const TEMA[] = {TEXT("i_2"), TEXT("i_3"), TEXT("i_0"), TEXT("behov_moro"), TEXT("venn"), TEXT("behov_mat"), TEXT("behov_sovn"), TEXT("m_flykter")}; // det folk prater om
// Et lite bilde i en snakkeboble
void Boble(UPensel& P, FVector2D Over, const TCHAR* Bilde, float Styrke, bool bSint)
{
	const FLinearColor Bunn = bSint ? FLinearColor(1.0f, 0.78f, 0.72f, Styrke) : FLinearColor(1.0f, 0.97f, 0.88f, Styrke), Kant(0.06f, 0.05f, 0.12f, Styrke);
	P.Flate(Over + FVector2D(-10, -19), FVector2D(20, 18), Kant); P.Flate(Over + FVector2D(-11, -18), FVector2D(22, 16), Kant); P.Flate(Over + FVector2D(-2, -2), FVector2D(4, 4), Kant); P.Flate(Over + FVector2D(-9, -18), FVector2D(18, 16), Bunn); P.Flate(Over + FVector2D(-10, -17), FVector2D(20, 14), Bunn); P.Flate(Over + FVector2D(-1, -3), FVector2D(2, 4), Bunn);
	const FFigur& F = P.Finn(FString(Bilde)); const double S = FMath::Min(1.0, 13.0 / FMath::Max(1.0f, FMath::Max(F.Storrelse.X, F.Storrelse.Y))); FStil K; K.Skala = FVector2D(S, S); K.Tone = Klar(Styrke); P.Figur(F, Over + FVector2D(0, -10) + FVector2D(F.Fot.X - F.Storrelse.X * 0.5, F.Fot.Y - F.Storrelse.Y * 0.5) * S, K);
}
}
using namespace dagligbilde;

void FDagligbilde::Hendt(const Hendelse& H, double Tid)
{
	if (H.med < 0 || (H.slag != Hendelse::Krangel && H.slag != Hendelse::Uvenner && H.slag != Hendelse::Forsonet && H.slag != Hendelse::Venner)) return;
	if (H.slag == Hendelse::Krangel && Moter.ContainsByPredicate([&](const FMote& M) { return M.Slag == Hendelse::Uvenner && Tid - M.Fra < 0.5 && (M.A == H.folk || M.B == H.folk) && (M.A == H.med || M.B == H.med); })) return; // krangelen som gjorde dem til uvenner
	Moter.RemoveAll([&](const FMote& M) { return M.A == H.folk || M.B == H.folk || M.A == H.med || M.B == H.med; }); Moter.Add({H.folk, H.med, H.slag, Tid});
}

bool FDagligbilde::Opptatt(int32 Id) const { return Moter.ContainsByPredicate([&](const FMote& M) { return M.A == Id || M.B == Id; }); }

// ------------------------------------------------ hva hver person gjør
FDagligbilde::FHvem FDagligbilde::Finn(const FNaa& N, const Folk& F, bool bSpeil) const
{
	FHvem H; const FVector2D* Her = N.Sted(F.id); if (!Her || !F.bane.empty() || F.steg > 0) return H; // den som går, tegnes som før
	const Bygd& B = *N.Bygd; H.Fot = *Her; H.Mot = *Her + FVector2D(bSpeil ? -20.0 : 20.0, 0.0); H.Id = F.id; H.bSpeil = bSpeil; H.bBarn = F.barn; H.bKald = F.kald();
	const auto Vend = [&](FVector2D Mot) { H.Mot = Mot; if (FMath::Abs(Mot.X - H.Fot.X) > 3.0) H.bSpeil = Mot.X < H.Fot.X; };
	const auto Tingen = [&](int32 Id) { const auto I = B.ting.find(Id); if (I != B.ting.end()) Vend(FVector2D((I->second.x + I->second.b * 0.5) * RUTEN, (I->second.y + I->second.h) * RUTEN - 4.0)); };

	// de to blir stående mot hverandre en liten stund etterpå, hvis ingen av dem har gått
	for (const FMote& M : Moter) if ((M.A == F.id || M.B == F.id) && N.Tid - M.Fra < VARER_I && F.plan.gjor != Gjor::Arbeid && F.plan.gjor != Gjor::Sov) if (const FVector2D* Q = N.Sted(M.A == F.id ? M.B : M.A); Q && FVector2D::Distance(*Q, H.Fot) < 3.2 * RUTEN)
	{
		Vend(*Q); H.Andre = M.A == F.id ? M.B : M.A; H.Gjor = M.Slag == Hendelse::Krangel || M.Slag == Hendelse::Uvenner ? EGjor::Krangler : M.Slag == Hendelse::Forsonet ? EGjor::Forsones : EGjor::Prater; return H;
	}
	if (F.plan.gjor == Gjor::Spis && F.plan.begynt)
	{
		H.Gjor = EGjor::Spiser; H.Igjen = FMath::Clamp(F.plan.igjen / 2500.0, 0.0, 1.0); H.Vare = F.plan.vare >= 0 && F.plan.vare < static_cast<int32>(UE_ARRAY_COUNT(MAT)) ? MAT[F.plan.vare] : nullptr; double Best = 3.5 * RUTEN;
		for (const Folk& M : B.folk) if (M.id != F.id && M.plan.gjor == Gjor::Spis && M.plan.begynt) if (const FVector2D* Q = N.Sted(M.id)) if (const double D = FVector2D::Distance(*Q, H.Fot); D < Best) { Best = D; H.bSelskap = true; H.Andre = M.id; Vend(*Q); }
		return H;
	}
	if (F.plan.gjor != Gjor::Dekk || !F.plan.begynt) return H;
	if (F.plan.behov == static_cast<int32>(Trang::Prat)) { if (const FVector2D* Q = N.Sted(F.plan.hvor)) { Vend(*Q); H.Andre = F.plan.hvor; H.Gjor = EGjor::Prater; } return H; }
	Tingen(F.plan.maal); const auto Ved = [&](auto Er) { for (const FIntPoint& D : {FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1)}) if (Er(F.x + D.X, F.y + D.Y)) { Vend(FVector2D((F.x + D.X + 0.5) * RUTEN, (F.y + D.Y + 0.7) * RUTEN)); return; } };
	switch (static_cast<Sted>(F.plan.hvor))
	{
	case Sted::Skog: H.Gjor = EGjor::DoSkog; break;
	case Sted::Elv: H.Gjor = EGjor::VaskerElv; Ved([&](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < B.B && Y < B.H && B.vann[Y * B.B + X] != 0; }); break;
	case Sted::Baal: H.Gjor = F.plan.behov == static_cast<int32>(Trang::Vask) ? EGjor::VaskerBotte : EGjor::Varmer; break;
	case Sted::Bronn: case Sted::Vaskeplass: H.Gjor = EGjor::VaskerBotte; break;
	case Sted::Utedo: case Sted::Badehus: case Sted::Vertshus: H.Gjor = EGjor::Inne; break;
	case Sted::Benk: H.Gjor = EGjor::Benk; break;
	case Sted::Langbord: H.Gjor = EGjor::Bord; break;
	default: break;
	}
	return H;
}

// ------------------------------------------------ tegningen
FDagligbilde::FKropp FDagligbilde::Tegn(const FNaa& N, const FHvem& H, const FString& Figur)
{
	FKropp Ut; if (H.Gjor == EGjor::Ingen || H.Gjor == EGjor::Inne) return Ut;
	UPensel& P = *N.P; const double Vei = H.bSpeil ? -1.0 : 1.0, T = N.Tid + H.Id * 1.7, Lav = H.bBarn ? 9.0 : 0.0; FLinearColor L = FMath::Lerp(N.Lys(H.Fot.X, H.Fot.Y), FLinearColor::White, 0.18f); L.A = 1.0f; if (H.bKald) L = Gang(L, FLinearColor(0.72f, 0.88f, 1.0f)); // blå av kulde
	const TCHAR* E = FMath::Frac(T * 0.26) < 0.03 ? TEXT("_b") : TEXT(""); double Vinkel = 0.0, X = 0.0, Y = 0.0; const bool bMin = FMath::FloorToInt32(N.Tid / 2.2) % 2 == (H.Id < H.Andre ? 0 : 1); // de to snakker etter tur
	const auto Ting = [&](const TCHAR* Navn, FVector2D D, double Skala, double Vri = 0.0, float Dekning = 1.0f, bool bEget = false) { FStil S; S.Tone = Gang(bEget ? FLinearColor::White : L, Klar(Dekning)); S.Skala = FVector2D(Skala, Skala); S.bSpeil = H.bSpeil; S.Vinkel = Vei * Vri; P.Figur(Navn, N.bVinter, H.Fot + FVector2D(Vei * D.X, D.Y), S); };
	const auto Damp = [&](FVector2D D, int32 Antall, float Styrke) { for (int32 I = 0; I < Antall; ++I) { const double A = FMath::Frac(N.Tid * 0.45 + I / static_cast<double>(Antall) + Slump(H.Id, 3)); Ting(TEXT("poff"), D + FVector2D(4.0 * FMath::Sin(N.Tid * 1.4 + I * 2.0), -20.0 * A), 0.3 + 0.4 * A, 0.0, static_cast<float>(Styrke * (1.0 - A) * FMath::Min(1.0, A * 5.0))); } };
	const auto Draaper = [&](FVector2D D, double Fart) { for (int32 I = 0; I < 5; ++I) { const double A = FMath::Frac(T * Fart + I * 0.2), Ut1 = (Slump(I, H.Id) - 0.4) * 16.0; FStil S; S.Tone = Gang(L, FLinearColor(0.62f, 0.9f, 1.0f, static_cast<float>(1.0 - A * A))); S.Skala = FVector2D(1.0, 1.5) * (0.9 - 0.4 * A); P.Figur(TEXT("prikk"), H.Fot + FVector2D(Vei * (D.X + Ut1 * A), D.Y - 14.0 * A + 24.0 * A * A), S); } }; // spruter opp og faller
	{ FStil S; S.Skala = FVector2D(0.6, 0.5); S.Tone = Klar(0.4f); P.Figur(TEXT("skygge"), H.Fot, S); }

	switch (H.Gjor)
	{
	case EGjor::Spiser: // med noen: sitter og prater mellom hver bit. Alene: står og spiser
		E = H.bSelskap ? FMath::Frac(T * 0.31) < 0.3 ? TEXT("_t") : TEXT("_s") : FMath::Frac(T * 2.0) < 0.5 ? TEXT("_m") : TEXT(""); Vinkel = Vei * (1.5 + 1.5 * FMath::Sin(T * 2.6)); break;
	case EGjor::VaskerElv: { const double Q = FMath::Frac(T * 0.38); E = Q < 0.55 ? TEXT("_f") : TEXT("_b"); Vinkel = Vei * (Q < 0.55 ? 17.0 + 5.0 * FMath::Sin(T * 9.0) : 2.0); if (N.bVinter) Vinkel += 1.3 * FMath::Sin(N.Tid * 38.0); break; } // øser opp vann, gnir ansiktet og rister seg. Skjelver om vinteren
	case EGjor::VaskerBotte: { const double Q = FMath::Frac(T * 0.3); E = Q < 0.5 ? TEXT("_f") : TEXT("_o"); Vinkel = Vei * (Q < 0.5 ? 9.0 + 4.0 * FMath::Sin(T * 8.0) : 2.5 * FMath::Sin(T * 11.0)); break; } // vrir kluten og skrubber seg
	case EGjor::Bader: case EGjor::DoSkog: E = FMath::Frac(T * 0.23) < 0.4 ? TEXT("_t") : TEXT("_s"); Y = H.Gjor == EGjor::DoSkog ? 2.0 : 0.0; break;
	case EGjor::Varmer: E = FMath::Frac(T * 0.09) < 0.35 ? TEXT("_f") : FMath::Frac(T * 0.17) < 0.2 ? TEXT("_t") : TEXT("_s"); Vinkel = Vei * (2.0 + 1.6 * FMath::Sin(T * 0.9)); break; // sitter, og strekker hendene mot varmen
	case EGjor::Benk: case EGjor::Bord: E = FMath::Frac(T * 0.13) < 0.12 ? TEXT("_t") : TEXT("_s"); Y = -8.0; Vinkel = 1.4 * FMath::Sin(T * 0.9); break;
	case EGjor::Prater:
		if (bMin) { E = FMath::Frac(T * 0.5) > 0.7 ? TEXT("_f") : FMath::Frac(T * 2.8) < 0.5 ? TEXT("_m") : TEXT(""); Y = -FMath::Abs(FMath::Sin(T * 6.0)) * 1.3; Vinkel = Vei * 2.0; } else Vinkel = 4.0 * FMath::Sin(T * 4.0) * FMath::Max(0.0, FMath::Sin(T * 0.8)); // den andre nikker
		break;
	case EGjor::Krangler: // lener seg fram og roper etter tur, og den andre snur på hodet
		if (bMin) { E = FMath::Frac(T * 1.7) < 0.45 ? TEXT("_o") : FMath::Frac(T * 3.4) < 0.5 ? TEXT("_m") : TEXT("_f"); X = Vei * 4.0 * FMath::Abs(FMath::Sin(T * 5.0)); Y = -FMath::Abs(FMath::Sin(T * 9.0)) * 2.4; Vinkel = Vei * (8.0 + 2.0 * FMath::Sin(T * 13.0)); } else { E = TEXT("_b"); X = -Vei * 2.0; Vinkel = -Vei * 5.0 + 3.0 * FMath::Sin(T * 7.0); }
		break;
	case EGjor::Forsones: { const double Naer = FMath::Clamp(FMath::Abs(H.Mot.X - H.Fot.X) * 0.5 - 11.0, 0.0, 24.0); X = Vei * Naer; Y = (H.Mot.Y - H.Fot.Y) * 0.5; E = FMath::Frac(T * 0.3) < 0.75 ? TEXT("_f") : TEXT("_b"); Vinkel = Vei * (6.0 + 1.5 * FMath::Sin(N.Tid * 2.0)); break; } // går helt inntil hverandre
	default: break;
	}

	if (H.bKald) Vinkel += 1.1 * FMath::Sin(N.Tid * 38.0 + H.Id);
	if (H.bPekt) Vinkel += 2.0 * FMath::Sin(N.Tid * 14.0);

	// det som ligger bak kroppen
	if (H.Gjor == EGjor::Bader) Ting(TEXT("badestamp_full"), FVector2D(0, 3), 1.0);
	Ut.Bilde = TEXT("f_") + Figur + E; Ut.Sted = H.Fot + FVector2D(X, Y); Ut.Stil.Tone = L; Ut.Stil.bSpeil = H.bSpeil; Ut.Stil.Vinkel = Vinkel; const double Pust = FMath::Sin(N.Tid * 2.4 + H.Id); Ut.Stil.Skala = FVector2D(1.0 - Pust * 0.010, 1.0 + Pust * 0.016) * (H.bPekt ? FOLK * 1.06 : FOLK); P.Figur(*Ut.Bilde, Ut.Sted, Ut.Stil);

	// og det som er foran: maten, bøtta, vannet, busken og det de snakker om
	switch (H.Gjor)
	{
	case EGjor::Spiser: { const double Bit = FMath::Abs(FMath::Sin(T * 2.6)); if (H.bSelskap) { Ting(TEXT("behov_mat"), FVector2D(9, -7), 0.75); Damp(FVector2D(9, -13), 2, 0.5f); } if (H.Vare) Ting(H.Vare, FVector2D(8.0 - 2.0 * Bit, (H.bSelskap ? -16.0 : -22.0) + Lav - 6.0 * Bit), 0.6 * (0.5 + 0.5 * H.Igjen)); break; }
	case EGjor::VaskerElv: { const double Q = FMath::Frac(T * 0.38); if (Q < 0.9) Draaper(FVector2D(10, Q < 0.55 ? -8.0 : -28.0 + Lav), Q < 0.55 ? 1.5 : 1.1); else for (const double V : {-12.0, 0.0, 12.0}) Ting(TEXT("skvett1"), FVector2D(V, -36.0 + Lav), 0.35, V * 4.0, 0.8f); if (N.bVinter) Damp(FVector2D(8, -32 + Lav), 2, 0.45f); break; }
	case EGjor::VaskerBotte: { const double Q = FMath::Frac(T * 0.3); Ting(TEXT("botte_full"), FVector2D(17, 3), 0.85); Damp(FVector2D(17, -14), 3, 0.6f); if (Q < 0.5) Draaper(FVector2D(12, -12), 1.2); else for (int32 I = 0; I < 3; ++I) { const double A = FMath::Frac(T * 0.9 + I / 3.0); Ting(TEXT("prikk"), FVector2D(-6.0 + I * 6.0 + 3.0 * FMath::Sin(T * 2.0 + I), -20.0 + Lav - 18.0 * A), 0.9 + 0.5 * Slump(I, H.Id), 0.0, static_cast<float>(0.8 * (1.0 - A)), true); } break; } // såpebobler
	case EGjor::Bader: Ting(TEXT("badestamp_foran"), FVector2D(0, 3), 1.0); Damp(FVector2D(0, -26), 4, 0.6f); break;
	case EGjor::DoSkog: { Ting(TEXT("busk"), FVector2D(1, 5), H.bBarn ? 0.85 : 1.0, 1.5 * FMath::Sin(T * 5.0) * FMath::Max(0.0, FMath::Sin(T * 0.9))); break; } // bare hodet er synlig
	case EGjor::Varmer: { const float A = static_cast<float>(0.12 + 0.04 * FMath::Sin(N.Tid * 7.0)); FStil S; S.Tone = FLinearColor(1.0f, 0.62f, 0.25f, A); S.Skala = FVector2D(0.9, 0.9); P.Figur(TEXT("glod"), H.Fot + FVector2D(Vei * 6.0, -14), S); break; }
	case EGjor::Prater: if (bMin && Slump(H.Id * 7, FMath::FloorToInt32(N.Tid / 4.4)) < 0.75) { const double Q = FMath::Frac(N.Tid / 2.2), S = FMath::Clamp(FMath::Min(Q * 8.0, (1.0 - Q) * 8.0), 0.0, 1.0); Boble(P, Ut.Sted + FVector2D(Vei * 6.0, -46.0 + Lav), TEMA[static_cast<int32>(Slump(H.Id, FMath::FloorToInt32(N.Tid / 4.4)) * UE_ARRAY_COUNT(TEMA))], static_cast<float>(S), false); } break;
	case EGjor::Krangler: if (bMin) { const double Q = FMath::Frac(N.Tid / 2.2), S = FMath::Clamp(FMath::Min(Q * 8.0, (1.0 - Q) * 8.0), 0.0, 1.0); Boble(P, Ut.Sted + FVector2D(Vei * 6.0 + FMath::Sin(N.Tid * 30.0), -47.0 + Lav), H.Id % 3 == 0 ? TEXT("m_slaass") : TEXT("uvenn"), static_cast<float>(S), true); if (FMath::Frac(T * 1.4) < 0.3) Ting(TEXT("poff"), FVector2D(-10, -2), 0.4, 0.0, 0.5f); } break;
	default: break;
	}
	return Ut;
}

void FDagligbilde::Over(const FNaa& N)
{
	Moter.RemoveAll([&](const FMote& M) { return N.Tid - M.Fra > VARER_I || M.Fra > N.Tid; });
	for (const FMote& M : Moter)
	{
		const FVector2D *A = N.Sted(M.A), *B = N.Sted(M.B); if (!A || !B || FVector2D::Distance(*A, *B) > 6.0 * RUTEN) continue;
		const FVector2D Midt = (*A + *B) * 0.5 - FVector2D(0, 58); const double Q = N.Tid - M.Fra; const bool bGod = M.Slag == Hendelse::Venner || M.Slag == Hendelse::Forsonet; if (M.Slag == Hendelse::Krangel) continue; // en vanlig krangel skal ikke bli en beskjed
		const double Sprett = Q < 0.3 ? 1.6 * FMath::Sin(Q / 0.3 * UE_DOUBLE_PI * 0.6) : 1.35; FStil S; S.Skala = FVector2D(Sprett, Sprett); S.Tone = Klar(static_cast<float>(FMath::Clamp(VARER_I - Q, 0.0, 1.0))); N.P->Figur(bGod ? TEXT("venn") : TEXT("uvenn"), Midt - FVector2D(0, 3.0 * FMath::Sin(Q * 2.5)), S);
		if (bGod) for (int32 I = 0; I < 5; ++I) { const double L = FMath::Frac(Q * 0.55 + I * 0.2); FStil K; K.Skala = FVector2D(0.45, 0.45); K.Tone = Klar(static_cast<float>((1.0 - L) * FMath::Clamp(VARER_I - Q, 0.0, 1.0))); N.P->Figur(TEXT("m_berger"), Midt + FVector2D((I - 2) * 11.0 + 4.0 * FMath::Sin(Q * 3.0 + I), 8.0 - 30.0 * L), K); }
	}
}
