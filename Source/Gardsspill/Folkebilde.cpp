// Hvordan folkene tegnes: gangen, verktøyet i hånden, og det de gjør akkurat nå
#include "Tegnehjelp.h"
#include "Kjerne/Hjelpere.h"
#include "Aakertegn.h"
#include "Natur.h"
#include "Husbilde.h"

using namespace gard;
using namespace tegning;

namespace
{
// hvor høyre skulder er på hver figur, regnet fra føttene. Hånden følger armen i bildene _f og _o fra skog.js
FVector2D Skulder(const FString& N) { return N.StartsWith(TEXT("@")) ? (N.EndsWith(TEXT("c")) ? FVector2D(2, -23) : FVector2D(7, -31)) : N == TEXT("ida") ? FVector2D(8, -34) : N == TEXT("bo") ? FVector2D(15, -35) : N == TEXT("ned") ? FVector2D(7, -33) : N == TEXT("ada") ? FVector2D(4, -33) : N.StartsWith(TEXT("barn")) ? FVector2D(4, -25) : FVector2D(8, -31); }
}

FKrigsbilde::FNaa ASkog::Krigen(double Dt)
{
	FKrigsbilde::FNaa N; N.P = P; N.Slag = Slaget; N.Hjorne = Slaghjorne; N.Tid = Tid; N.Dt = Dt; N.bVinter = Bygd.Tid() == Aarstid::Vinter; N.bGrovt = Zoom < 0.9; N.Lys = [this](double X, double Y) { return Lys(X, Y); }; N.bUte = Slagute();
	N.Figur = [this](const herjing::Kar& K) -> FString
	{
		if (Slagute() && Bygd::Deler) // våre er de som angriper, og de andre bor der
		{
			if (const Folk* F = K.angriper ? Bygd.Paatog(K.id) : nullptr) return P->Person(Bygd.Klaer(*F));
			for (const nabo::Flokk& F : Bygd.utland.flokker) if (!K.angriper && F.id == Bygd.uteslag.flokk && F.til >= 0) if (const nabo::Folkeflokk& L = Bygd.utland.byer[static_cast<size_t>(F.til)].folk; K.id < static_cast<int32>(L.size())) return Byfolket(L[static_cast<size_t>(K.id)]).Figur;
		}
		if (const FVis* V = K.angriper ? nullptr : Vis.Find(K.id); V && !V->Figur.IsEmpty()) return V->Figur;
		if (const nabo::Innbygger* Q = K.angriper ? nullptr : hjelpere::Hvem(Bygd.utland, K.id); Q && Bygd::Deler) return Byfolket(*Q, 0).Figur; // en alliert
		if (K.angriper) for (const nabo::Flokk& F : Bygd.utland.flokker) if (F.id == Bygd.strid.flokk && K.id < static_cast<int32>(F.hvem.size())) return Byfolket(F.hvem[static_cast<size_t>(K.id)], K.vil, K.id == 0).Figur;
		static const TCHAR* const FREMMEDE[] = {TEXT("f_tor"), TEXT("f_finn"), TEXT("f_sam"), TEXT("f_jo"), TEXT("f_erik"), TEXT("f_omar"), TEXT("f_nils"), TEXT("f_astrid"), TEXT("f_signe"), TEXT("f_liv")}; return FString(FREMMEDE[static_cast<uint32>(K.id) * 2654435761u % UE_ARRAY_COUNT(FREMMEDE)]).Mid(2); // til de får egne klær, se folkelag::Slagdrakt
	};
	return N;
}

FDagligbilde::FNaa ASkog::Dagligdag()
{
	return {P, &Bygd, Tid, Bygd.Tid() == Aarstid::Vinter, [this](double X, double Y) { return Lys(X, Y); }, [this](int32 Id) -> const FVector2D* { const FVis* O = Vis.Find(Id); return O ? &O->Sted : nullptr; }};
}

void ASkog::TegnFolk(const Folk& F, FVis& V)
{
	const FString Vesen = UTF8_TO_TCHAR(F.figur.c_str()); // måten å gå, prate og bruke fritiden på
	V.Bilde.Reset(); const bool bSover = F.plan.gjor == Gjor::Sov && F.bane.empty() && F.steg == 0, bGaar = F.steg > 0 && Fart > 0;
	if (IHuset(F)) return; // ligger inne i huset eller i legehytta
	if (Bygd::IKlassen(F) || Bygd::PaaKroa(F)) return; // sitter inne på skolen eller kroa
	const FVector2D Fot = V.Sted; FLinearColor L = Lys(Fot.X, Fot.Y); L = FMath::Lerp(L, FLinearColor::White, 0.18f); L.A = 1.0f; FStil S; S.Tone = L; S.bSpeil = V.bSpeil;
	if (F.kald()) S.Tone = L = Gang(L, FLinearColor(0.72f, 0.88f, 1.0f)); // blå av kulde
	if (Valgt == F.id) { FStil K; const double Q = 1.0 + 0.05 * FMath::Sin(Tid * 6.0); K.Skala = FVector2D(1.05, 0.6) * Q; K.Tone = Farge(Gull); P->Figur(TEXT("ring"), Fot, K); }
	if (!bSover && Start <= 0.0 && F.antall == 0 && V.Vaakn <= 0.0) if (FDagligbilde::FHvem H = Daglig.Finn(Dagligdag(), F, V.bSpeil); H.Gjor != FDagligbilde::EGjor::Ingen)
	{
		H.bPekt = Dra == EDra::Ingen && Pektnaa == F.id; const FDagligbilde::FKropp K = FDagligbilde::Tegn(Dagligdag(), H, V.Figur); if (bTest && !K.Bilde.IsEmpty()) Brukt.Add(K.Bilde); V.Bilde = K.Bilde; V.Bildested = K.Sted; V.Stil = K.Stil; return;
	}
	{ FStil K; K.Skala = FVector2D(0.6, 0.5); K.Tone = FLinearColor(1, 1, 1, 0.4f); P->Figur(TEXT("skygge"), Fot, K); }
	const bool bHover = Dra == EDra::Ingen && Start <= 0.0 && Pektnaa == F.id, bStille = F.bane.empty() && F.steg == 0, bFri = (F.plan.gjor == Gjor::Ingenting || F.plan.gjor == Gjor::Dekk) && bStille, bMot = V.bSpeil;
	const double Puls = Tid + F.id * 1.7, Blunk = FMath::Fmod(Puls, 3.9); double Y = 0.0, Vinkel = 0.0; FVector2D Sk(1, 1); const TCHAR* Bilde = Blunk < 0.13 || (Blunk > 0.3 && Blunk < 0.4 && F.id % 2) ? TEXT("_b") : TEXT("");
	const auto Vis1 = [&](const TCHAR* E) { const FString N = TEXT("f_") + V.Figur + E; if (bTest) Brukt.Add(N); S.Skala = Sk * FS; V.Bilde = N; V.Bildested = Fot + FVector2D(0, Y * FS); V.Stil = S; P->Figur(*N, V.Bildested, S); };
	const TCHAR* Redskap = nullptr; double Sving = 0.0; const double St = FMath::Fmod(Tid * 1.7 + F.id * 0.37, 1.0); bool bMat = false;
	if (bSover || Start > 4.5)
	{
		S.Vinkel = bMot ? 84.0 : -84.0; S.Skala = FVector2D(1.0 + 0.025 * FMath::Sin(Tid * 1.6 + F.id), 1.0) * FS; const FString N = TEXT("f_") + V.Figur + TEXT("_b"); if (bTest) Brukt.Add(N); V.Bilde = N; V.Bildested = Fot + FVector2D(bMot ? -34 : 34, -10) * FS; V.Stil = S; P->Figur(*N, V.Bildested, S);
		for (int32 I = 0; I < 2; ++I) { const double Q = FMath::Fmod(Tid * 0.45 + F.id * 0.3 + I * 0.5, 1.0); P->Tekst(TEXT("z"), Fot + FVector2D((bMot ? 18 : -18) + Q * 10.0, -20 - Q * 22.0), Farge(0xdfe8ff, static_cast<float>(FMath::Sin(Q * UE_DOUBLE_PI))), 1.0 + I * 0.0, 0.5); }
		return;
	}
	{ const double B = FMath::Sin(Tid * 2.4 + F.id); Sk = FVector2D(1.0 - B * 0.010, 1.0 + B * 0.016); } // puster
	if (bGaar)
	{
		// fire takter: høyt på beinet, ned, andre beinet, ned
		const int32 Takt = static_cast<int32>(V.Hopp / (UE_DOUBLE_PI * 0.5)) % 4; Bilde = Takt == 0 ? TEXT("_1") : Takt == 2 ? TEXT("_2") : TEXT(""); const double H = FMath::Abs(FMath::Cos(V.Hopp - UE_DOUBLE_PI * 0.25)); Y = -H * 2.5; Vinkel = FMath::Sin(V.Hopp) * 2.4 + (bMot ? -2.0 : 2.0) * (F.stegAlt < 6 ? 1.0 : 0.3); Sk = FVector2D(1.0, 1.0 + H * 0.02);
		if (Vesen == TEXT("ned")) Vinkel *= 1.7; if (Vesen == TEXT("ada")) Y *= 0.4; if (Vesen == TEXT("bo")) Vinkel += FMath::Sin(V.Hopp) * 2.5; // hver sin måte å gå på
		if (!F.barn && (F.gammel || F.alder >= familie::ALDER_GAMMEL)) { Y *= 0.4; Vinkel = Vinkel * 0.5 + (bMot ? -4.0 : 4.0); } else if (F.barn && F.alder < 4) { Y *= 0.7; Vinkel *= 1.7; } // gamle går rolig og litt bøyd, og de minste vagger
	}
	else if (V.Vaakn > 0.0) { const double Q = FMath::Sin(FMath::Min(1.0, V.Vaakn) * UE_DOUBLE_PI); Bilde = V.Vaakn > 0.5 ? TEXT("_o") : TEXT("_b"); Sk = FVector2D(1.0 - Q * 0.05, 1.0 + Q * 0.09); Vinkel = Q * (bMot ? 5.0 : -5.0); } // strekker seg om morgenen
	else if (F.plan.gjor == Gjor::Arbeid && bStille)
	{
		const TCHAR* N[] = {nullptr, TEXT("r_oks"), TEXT("r_hakke"), TEXT("r_stang"), TEXT("r_kanne"), TEXT("r_hammer"), nullptr, TEXT("r_kurv"), F.plan.sted >= 0 ? TEXT("r_spade") : TEXT("r_oks"), TEXT("r_kikkert"), TEXT("r_hammer_jern"), TEXT("r_spyd")}; const int32 Nr = static_cast<int32>(F.plan.jobb); Redskap = Nr < static_cast<int32>(UE_ARRAY_COUNT(N)) ? N[Nr] : nullptr; const double Vei = bMot ? -1.0 : 1.0;
		if (F.plan.jobb == Jobb::Fiske) { const double Napp = FMath::Fmod(Puls, 5.0); Sving = FMath::Sin(Tid * 1.5) * 4.0 + 12.0 - (Napp < 0.5 ? FMath::Sin(Napp * 2.0 * UE_DOUBLE_PI) * 26.0 : 0.0); Bilde = TEXT("_f"); }
		else if (F.plan.jobb == Jobb::Dyrk) { Sving = 26.0 + FMath::Sin(Tid * 5.0) * 16.0; Vinkel = Vei * (7.0 + FMath::Sin(Tid * 2.5) * 3.0); Bilde = TEXT("_f"); if (F.plan.antall > 0) { Redskap = nullptr; Y = FMath::Abs(FMath::Sin(Tid * 6.0)) * 3.0; } }
		else if (F.plan.jobb == Jobb::Vakt) { Sving = 6.0 + FMath::Sin(Tid * 1.1 + F.id) * 3.0; Bilde = Blunk < 0.13 ? TEXT("_b") : TEXT("_f"); } // står stille med spydet og ser seg om
		else { Sving = St < 0.65 ? FMath::Lerp(30.0, -48.0, FMath::SmoothStep(0.0, 0.65, St)) : St < 0.78 ? FMath::Lerp(-48.0, 66.0, (St - 0.65) / 0.13) : FMath::Lerp(66.0, 30.0, (St - 0.78) / 0.22); Vinkel = Vei * Sving * 0.13; Bilde = Sving < -4.0 ? TEXT("_o") : TEXT("_f"); const double Slag1 = St > 0.75 ? FMath::Exp(-(St - 0.75) * 14.0) : 0.0; Sk = FVector2D(1.0 + Slag1 * 0.06, 1.0 - Slag1 * 0.08); }
	}
	else if (F.plan.gjor == Gjor::Spis && F.plan.begynt) { bMat = true; Bilde = FMath::Fmod(Puls, 0.5) < 0.25 ? TEXT("_m") : TEXT(""); }
	else if (bFri && F.fritid == Fritid::Sitt) { Bilde = Blunk < 0.16 || FMath::Fmod(Puls, 11.0) > 9.4 ? TEXT("_t") : TEXT("_s"); Vinkel = FMath::Sin(Tid * 0.9 + F.id) * 1.6; } // døser av og til
	else if (bFri && F.fritid == Fritid::Prat)
	{
		const bool bSnakker = (static_cast<int32>(Tid / 2.4) + (F.id < F.med ? 1 : 0)) % 2 == 0;
		if (bSnakker) { Bilde = FMath::Fmod(Puls, 1.9) > 1.3 ? TEXT("_f") : FMath::Fmod(Tid * 6.0, 2.0) < 1.0 ? TEXT("_m") : TEXT(""); Y = -FMath::Abs(FMath::Sin(Tid * 6.0)) * 1.5; }
		else Vinkel = FMath::Sin(Tid * 4.0) * FMath::Max(0.0, FMath::Sin(Tid * 0.8 + F.id)) * 4.0; // nikker
	}
	else if (bFri && F.fritid == Fritid::Egen)
	{
		if (Vesen == TEXT("ned")) { Bilde = TEXT("_x"); Vinkel = FMath::Sin(Tid * 34.0) * 1.6; Y = -FMath::Abs(FMath::Sin(Tid * 9.0)) * 3.0; } // skvetter
		else if (Vesen == TEXT("ida")) { const double Q = FMath::Sin(Tid * 5.0); Bilde = Q > 0.0 ? TEXT("_o") : TEXT("_f"); Sk = FVector2D(1.0 + Q * 0.04, 1.0 - Q * 0.05); } // trener
		else if (Vesen == TEXT("bo")) { Bilde = FMath::Fmod(Tid, 1.6) < 0.8 ? TEXT("_m") : TEXT("_b"); Vinkel = (bMot ? 1.0 : -1.0) * (5.0 + FMath::Sin(Tid * 2.0) * 2.0); } // koser med fuglen
		else if (Vesen == TEXT("ada")) { Bilde = TEXT("_b"); Vinkel = FMath::Sin(Tid * 7.0) * 3.0 * FMath::Max(0.0, FMath::Sin(Tid * 1.3)); } // rister på hodet
		else { Bilde = FMath::Fmod(Tid * 3.0, 2.0) < 1.0 ? TEXT("_o") : TEXT("_f"); Y = -FMath::Abs(FMath::Sin(Tid * 4.7)) * 3.0; } // vinker
	}
	else if (F.antall > 0) Bilde = TEXT("_f");
	if (bHover) { Vinkel += FMath::Sin(Tid * 14.0) * 2.0; Sk *= 1.06; if (bFri && F.fritid != Fritid::Sitt) Bilde = TEXT("_o"); } // vinker til deg
	if (F.kald() && !bGaar) Vinkel += FMath::Sin(Tid * 38.0 + F.id) * 1.1; // skjelver
	if (V.Sprett > 0.0) { const double Q = FMath::Sin(V.Sprett * 16.0) * V.Sprett * 0.16; Sk *= FVector2D(1.0 + Q, 1.0 - Q); }
	S.Vinkel = Vinkel; Vis1(Bilde); const double Vei = bMot ? -1.0 : 1.0; const FVector2D Sku = Skulder(V.Figur), Haand = (Sku + (FCString::Strcmp(Bilde, TEXT("_o")) == 0 ? FVector2D(9, -16) : FVector2D(13, 3))) * FS;
	if (Redskap) { FStil K; K.Tone = L; K.Skala = FVector2D(FS, FS) * 1.08; K.Vinkel = Vei * Sving; K.bSpeil = bMot; P->Figur(Redskap, Fot + FVector2D(Vei * Haand.X, Y * FS + Haand.Y + 1.5), K); }
	if (bMat && F.plan.vare >= 0) { FStil K; K.Tone = L; K.Skala = FVector2D(0.6, 0.6) * (0.5 + 0.5 * FMath::Clamp(F.plan.igjen / 2500.0, 0.0, 1.0)); P->Figur(Varefigur[F.plan.vare], Fot + FVector2D(Vei * 7.0, -24.0 + FMath::Sin(Tid * 12.5) * 1.5), K); }
	for (int32 I = 0; I < FMath::Min(5, (F.antall + 1) / 2); ++I) { FStil K; K.Tone = L; K.Skala = FVector2D(0.78, 0.78); P->Figur(Varefigur[F.vare], Fot + FVector2D((I % 2) * 4.0 - 1.5 + (bGaar ? 0.0 : Vei * 6.0), Y * FS - 15.0 - I * 5.5), K); }
}

bool ASkog::Skjult(FVector2D Fot) const
{
	for (const Slag S : {Slag::Hus, Slag::Skole, Slag::Kro, Slag::Lager, Slag::Sankerhytte, Slag::Skogvokterhytte, Slag::Gruvehus, Slag::Smie, Slag::Vakttaarn, Slag::Legehytte}) for (const int Id : Bygd.Alle(S))
	{
		const Ting& T = Bygd.ting.at(Id); if (T.slag == Slag::Hus) { if (Fot.Y < Husfot(T).Y - 4.0 && Ihus(T, Fot)) return true; continue; } const double X = FMath::Abs(Fot.X - (T.x + T.b * 0.5) * R), Y = (T.y + T.h) * R - 4.0 - Fot.Y;
		const bool bNiva = Bygd::Tallene(S, 1) != nullptr; if (X < (bNiva ? 48.0 : Byggmaal(S).X - 4.0) && Y > 4.0 && Y < (bNiva ? Bygghoyde(T) - 6.0 : Byggmaal(S).Y)) return true; // det som kan bygges ut, er så høyt som bildet av nivået
	}
	const FIntPoint Q = Rute(Fot); if (Q.X >= 0 && Q.Y >= 0 && Q.X < Bygd.B && Q.Y + 1 < Bygd.H && !Sandstein(Q.X, Q.Y + 1)) if (const Ting* T = Bygd.Paa(Q.X, Q.Y + 1); T && T->slag == Slag::Berg) return true; // rett bak en knaus
	return false;
}
