// Skolen på skjermen: panelet som viser læreren og elevene, og der spilleren velger hvem som underviser.
// Reglene står i Kjerne/Skoledag.cpp og Kjerne/Skole.cpp. Barna velger selv mellom skole og lett arbeid, og kortet til barnet har knappene som overstyrer det
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double BR = 232.0, HO = 186.0, ELEVB = 53.0, ELEVH = 42.0, KANDB = 106.0, KANDH = 28.0, KORTHODE = 60.0; // panelet, en elev, en det går an å velge, og INNHOLD i Personkort.cpp
constexpr int32 PER_LINJE = 4, KANDIDATER = 6;
const FLinearColor Svak = UPensel::Farge(0x8f9cc4), Daarlig = UPensel::Farge(0xff8a7c), God = UPensel::Farge(0x8ff0b4);
FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
}

// ------------------------------------------------ hvor alt står, og hva musa treffer
const Ting* ASkog::Skolen() const { const auto I = Bygd.ting.find(Hytte); return I != Bygd.ting.end() && I->second.slag == Slag::Skole ? &I->second : nullptr; }
ASkog::FBoks ASkog::Skoleboks() const
{
	// ved siden av skolen, på den siden det er plass, som panelet til hyttene
	const Ting* T = Skolen(); if (!T) return {}; const double Z = Zoom / Flateskala(); const FVector2D M = ((FVector2D(T->x + T->b * 0.5, T->y + T->h * 0.5) * R - Kamera) * Zoom + Vindu * 0.5) / Flateskala();
	double X = M.X + 112.0 * Z + 8.0; if (X + BR > Flatebredde() - MARG) X = M.X - 112.0 * Z - 8.0 - BR; X = FMath::Clamp(X, MARG, FMath::Max(MARG, Flatebredde() - MARG - BR));
	const double Topp = Vinterpanel() && X + BR > Vintersted().X - 6.0 ? Vintersted().Y + VH + 8.0 : LISTETOPP; return {FVector2D(X, FMath::Clamp(M.Y - HO * 0.5, Topp, FMath::Max(Topp, 540.0 - MARG - KH - 8.0 - HO))), FVector2D(BR, HO)};
}
ASkog::FBoks ASkog::Laererboks() const { return {Skoleboks().Sted + FVector2D(8.0, 24.0), FVector2D(BR - 16.0, 30.0)}; }
ASkog::FBoks ASkog::Elevboks(int32 I) const { return {Skoleboks().Sted + FVector2D(8.0 + (I % PER_LINJE) * (ELEVB + 1.3), 74.0 + (I / PER_LINJE) * (ELEVH + 3.0)), FVector2D(ELEVB, ELEVH)}; }
ASkog::FBoks ASkog::Kandidatboks(int32 I) const { return {Skoleboks().Sted + FVector2D(8.0 + (I % 2) * (KANDB + 4.0), 74.0 + (I / 2) * (KANDH + 2.0)), FVector2D(KANDB, KANDH)}; }
bool ASkog::SkolepanelUnder(FVector2D Skjerm) const { return Skolen() && Skoleboks().Har(TilFlate(Skjerm)); }

// De som passer best til å undervise. Er flere like gode, kommer de ledige først
TArray<int32> ASkog::Kandidater() const
{
	const Ting* T = Skolen(); const Folk* L = T ? Bygd.Laereren(T->id) : nullptr; std::vector<const Folk*> Alle; for (const Folk& F : Bygd.folk) if (!F.barn && &F != L) Alle.push_back(&F);
	std::sort(Alle.begin(), Alle.end(), [](const Folk* A, const Folk* B) { const int32 X = Dyktig(*A, Jobb::Laerer), Y = Dyktig(*B, Jobb::Laerer); if (X != Y) return X > Y; const bool bA = A->jobb == Jobb::Ingen, bB = B->jobb == Jobb::Ingen; return bA != bB ? bA : A->id < B->id; });
	TArray<int32> Ut; for (const Folk* F : Alle) if (Ut.Num() < KANDIDATER) Ut.Add(F->id); return Ut;
}
void ASkog::Skoleklikk()
{
	const FVector2D M = TilFlate(Mus); if (Laererboks().Har(M)) { bVelgLaerer = !bVelgLaerer; Lyd->Spill(ELyd::Klikk); return; }
	if (bVelgLaerer) { const TArray<int32> K = Kandidater(); for (int32 I = 0; I < K.Num(); ++I) if (Kandidatboks(I).Har(M)) { if (Bygd.VelgLaerer(Hytte, K[I])) Kvitter(K[I], Vis.Contains(K[I]) ? Vis[K[I]].Sted : Hjem()); bVelgLaerer = false; return; } return; }
	const std::vector<int> E = Bygd.Elever(Hytte); for (int32 I = 0; I < static_cast<int32>(E.size()); ++I) if (Elevboks(I).Har(M)) { Hytte = 0; Velg(E[I], false); return; } // et klikk på en elev åpner kortet til barnet
}

// ------------------------------------------------ det skolen trenger nå, og fargen på setningen
FString ASkog::Skolestatus(const Ting& T, FLinearColor& Tone) const
{
	const Folk* L = Bygd.Laereren(T.id); int32 Barn = 0; for (const Folk& F : Bygd.folk) Barn += F.barn && F.alder >= skole::SKOLE_FRA;
	Tone = Farge(Gull); if (!L) return Barn ? TEXT("The children need a teacher") : TEXT("No teacher, and no children to teach");
	if (!Barn) return FString::Printf(TEXT("Children start school when they are %d days old"), skole::SKOLE_FRA);
	const std::vector<int> E = Bygd.Elever(T.id); if (E.empty()) { if (Bygd.Mat() < skole::NOD * Bygd.MatPerDag()) { Tone = Daarlig; return TEXT("Food is short, so the children help at home"); } for (const Folk& F : Bygd.folk) if (F.barn && F.skoledag.gjor == skole::Gjor::Hjelper) return TEXT("The children are working today"); return TEXT("Class starts tomorrow morning"); }
	int32 Inne = 0; for (const Folk& F : Bygd.folk) Inne += F.barn && Bygd::IKlassen(F) && F.plan.maal == T.id;
	if (Bygd::IKlassen(*L)) { Tone = God; return Inne ? FString::Printf(TEXT("In class: %d of %d"), Inne, static_cast<int32>(E.size())) : FString(TEXT("Waiting for the children")); }
	Tone = Farge(Krem); return L->grunn == Grunn::SkolenUt ? Ord(Bygd::Tekst(Grunn::SkolenUt)) : FString(TEXT("The teacher is not here right now"));
}

// ------------------------------------------------ kortet til et barn: hva det gjør om dagen
namespace
{
struct FBarnevalg { skole::Vil Vil; Jobb J; const TCHAR* Navn; const TCHAR* Bilde; double Skala; };
constexpr FBarnevalg Barnevalg[] = {{skole::Vil::Selv, Jobb::Ingen, TEXT("Own choice"), TEXT("t_vaar"), 0.7}, {skole::Vil::Skole, Jobb::Ingen, TEXT("School"), TEXT("r_bok"), 0.5}, {skole::Vil::Arbeid, Jobb::Dyrk, TEXT("Farm"), TEXT("r_kanne"), 0.5}, {skole::Vil::Arbeid, Jobb::Sank, TEXT("Gather"), TEXT("r_kurv"), 0.5}, {skole::Vil::Arbeid, Jobb::Baer, TEXT("Carry"), TEXT("i_0"), 0.75}};
bool Valgt1(const Folk& F, const FBarnevalg& V) { return F.skoledag.vil == V.Vil && F.skoledag.onske == V.J; }
}
TArray<ASkog::FBoks> ASkog::Barneknapper() const
{
	TArray<FBoks> Ut; const Folk* F = nullptr; for (const Folk& A : Bygd.folk) if (A.id == Valgt) F = &A; if (!F || !F->barn || F->alder < skole::SKOLE_FRA) return Ut;
	const double Bredde = (Panelmaal().X - 12.0) / 3.0; for (int32 I = 0; I < UE_ARRAY_COUNT(Barnevalg); ++I) Ut.Add({Panelsted + FVector2D(8.0 + (I % 3) * Bredde, KORTHODE + 22.0 + (I / 3) * 40.0), FVector2D(Bredde - 4.0, 36.0)}); return Ut;
}
int32 ASkog::BarneknappUnder(FVector2D Skjerm) const { if (!Valgt || Kortside() != KORT_JOBB) return -1; const TArray<FBoks> K = Barneknapper(); for (int32 I = 0; I < K.Num(); ++I) if (K[I].Har(TilFlate(Skjerm))) return I; return -1; }
bool ASkog::Skolebarn(int32 Id) const { for (const Folk& F : Bygd.folk) if (F.id == Id) return F.barn && F.alder >= skole::SKOLE_FRA; return false; }
void ASkog::Barneknapp(int32 I)
{
	if (!Bygd.VelgDag(Valgt, Barnevalg[I].Vil, Barnevalg[I].J)) { Lyd->Spill(ELyd::Feil); return; }
	Vis.FindOrAdd(Valgt).Sprett = 1.0; Lyd->Spill(ELyd::Kort); // kortet blir stående, så man ser hva som er valgt
}
void ASkog::TegnBarnevalg(const Folk& F, FVector2D Inn)
{
	const FVector2D H = Panelsted + Inn; const TArray<FBoks> K = Barneknapper();
	P->Tekst(UTF8_TO_TCHAR(skole::Tekst(F.skoledag.hvorfor)), H + FVector2D(10, KORTHODE + 2), Svak); const int32 Over = BarneknappUnder(Mus);
	if (const FString T = Ord(skole::Tekst(F.skolegang, true)); !T.IsEmpty()) P->Tekst(T, H + FVector2D(10, KORTHODE + 110), Farge(Krem)); // det barnet har gjort til nå
	for (int32 I = 0; I < K.Num(); ++I)
	{
		const bool bNaa = Valgt1(F, Barnevalg[I]), bO = I == Over; const FVector2D Q = K[I].Sted + Inn - FVector2D(0, bO ? 2 : 0); const double M = K[I].Str.X * 0.5;
		P->Panel(Q, K[I].Str, bNaa ? Farge(Gull) : bO ? Farge(0x3a4f86) : Farge(Panelfarge), 0.0); Ikon(Barnevalg[I].Bilde, Q + FVector2D(M, 12), Barnevalg[I].Skala);
		P->Tekst(Barnevalg[I].Navn, Q + FVector2D(M, 22), bNaa ? Farge(Morkt) : bO ? FLinearColor::White : Farge(Krem), 1.0, 0.5, !bNaa);
	}
}

// ------------------------------------------------ panelet
void ASkog::TegnSkolepanel()
{
	const Ting* T = Skolen(); if (!T) return;
	const FBoks Boks = Skoleboks(); const FVector2D H = Boks.Sted, M = TilFlate(Mus); P->Panel(H - FVector2D(1.5, 1.5), Boks.Str + FVector2D(3, 3), Farge(Gull, 0.9f), 2.0); P->Panel(H, Boks.Str, Farge(Morkt), 0.0);
	P->Tekst(TEXT("School"), H + FVector2D(10, 7), Farge(Gull)); const std::vector<int> E = Bygd.Elever(T->id); P->Tekst(FString::Printf(TEXT("%d of %d places"), static_cast<int32>(E.size()), skole::PLASSER), H + FVector2D(BR - 30, 7), Svak, 1.0, 1.0); Tegnkryss(Kryss(Boks));

	// læreren. Et klikk viser hvem andre som kan ta jobben
	const Folk* L = Bygd.Laereren(T->id); { const FBoks K = Laererboks(); const bool bO = K.Har(M); P->Panel(K.Sted, K.Str, bO ? Farge(0x3a4f86) : Farge(Panelfarge), 0.0);
		if (L) { Ansikt(*L, K.Sted + FVector2D(3, 3), 24, Farge(0x3a4f86)); P->Tekst(Ord(L->navn), K.Sted + FVector2D(33, 5), Farge(Krem)); const std::string N = skole::Tekst(L->skolegang, false); P->Tekst(L->skolegang.undervist ? Ord(N) : FString(TEXT("New teacher")), K.Sted + FVector2D(33, 17), Svak); }
		else { Ikon(TEXT("r_bok"), K.Sted + FVector2D(15, 15), 0.5, 0.6f); P->Tekst(TEXT("No teacher"), K.Sted + FVector2D(33, 11), Svak); }
		P->Tekst(bVelgLaerer ? TEXT("Cancel") : L ? TEXT("Change") : TEXT("Choose"), K.Sted + FVector2D(K.Str.X - 8, 11), bO ? FLinearColor::White : Farge(Gull), 1.0, 1.0); }

	FLinearColor Tone; FString Nederst = Skolestatus(*T, Tone);
	if (bVelgLaerer)
	{
		P->Tekst(TEXT("Who should teach?"), H + FVector2D(10, 60), Farge(Krem)); const TArray<int32> Hvem = Kandidater();
		for (int32 I = 0; I < Hvem.Num(); ++I) if (const Folk* F = Bygd.Finn(Hvem[I]))
		{
			const FBoks K = Kandidatboks(I); const bool bO = K.Har(M); const int32 N = Dyktig(*F, Jobb::Laerer); P->Panel(K.Sted, K.Str, bO ? Farge(0x3a4f86) : Farge(Panelfarge), 0.0); Ansikt(*F, K.Sted + FVector2D(2, 2), 24, Farge(0x3a4f86)); P->Tekst(Ord(F->navn), K.Sted + FVector2D(30, 4), Farge(Krem));
			P->Tekst(N >= 115 ? TEXT("Great teacher") : N >= 100 ? TEXT("Good teacher") : N >= 85 ? TEXT("Fair teacher") : TEXT("Poor teacher"), K.Sted + FVector2D(30, 16), N >= 100 ? God : N >= 85 ? Farge(Gull) : Daarlig);
			if (bO) { const FYrke* Y = Yrke(F->jobb); Nederst = Y ? Ord(F->navn) + TEXT(" stops being a ") + FString(Y->Navn).ToLower() : Ord(F->navn) + TEXT(" is free now"); Tone = Farge(Krem); }
		}
		if (Hvem.Num() < 1) P->Tekst(TEXT("There are no other adults"), H + FVector2D(10, 80), Svak);
	}
	else
	{
		P->Tekst(TEXT("Pupils"), H + FVector2D(10, 60), Farge(Krem));
		for (int32 I = 0; I < skole::PLASSER; ++I)
		{
			const FBoks K = Elevboks(I); const Folk* F = I < static_cast<int32>(E.size()) ? Bygd.Finn(E[I]) : nullptr; const bool bO = F && K.Har(M); P->Panel(K.Sted, K.Str, bO ? Farge(0x3a4f86) : Farge(Panelfarge, F ? 1.0f : 0.45f), 0.0); if (!F) continue;
			Ansikt(*F, K.Sted + FVector2D(ELEVB * 0.5 - 11, 2), 22, Farge(0x3a4f86)); P->Tekst(Ord(F->navn), K.Sted + FVector2D(ELEVB * 0.5, 26), Farge(Krem), 1.0, 0.5);
			P->Flate(K.Sted + FVector2D(5, 37), FVector2D(ELEVB - 10, 2), Farge(0x3a4a78)); P->Flate(K.Sted + FVector2D(5, 37), FVector2D((ELEVB - 10) * skole::Skolering(F->skolegang) / 100.0, 2), Farge(Gront)); // hvor langt barnet er kommet
			if (bO) { Nederst = FString::Printf(TEXT("%s: %d of %d school days done"), *Ord(F->navn), FMath::Min(F->skolegang.dager, skole::SKOLETID), skole::SKOLETID); Tone = Farge(Krem); }
		}
	}
	P->Flate(H + FVector2D(10, HO - 22), FVector2D(BR - 20, 1), Farge(0x3a4a78)); P->Tekst(Nederst, H + FVector2D(10, HO - 16), Tone);
}
