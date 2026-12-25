// Tegnene fra byens ånd: panelet der spilleren velger en sak og et tegn, det som så skjer på kartet, og hva de som så det, tror det betyr.
// Reglene ligger i Kjerne/Aand.h (prisen og hvem som ser det) og Kjerne/Tegn.h (hva de tenker), og bildene i Aandbilde. Spilleren kan bare hinte. Folk bestemmer selv
#include "Aandbilde.h"
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double PB = 240.0, INN = 12.0, RADH = 18.0, LINJE = 13.0, FANEH = 36.0, KORTH = 31.0, KNAPPH = 24.0; // bredden på panelet, luften i kanten, og høydene
constexpr double SAKEN = 50.0, STEMMER = 71.0, FANENE = 92.0, MOTIVENE = 134.0, HVEM = 104.0;                   // der delene begynner, regnet fra toppen
constexpr double TENKER = 5.0, LESES = 1.9, TAKT = 1.0, SYNES = 14.0;                                          // sekunder før folk har tenkt ferdig, så lenge en tanke står over dem, det meste mellom to av dem, og så lenge tegnet synes
constexpr int32 KORTENE = 7, TANKENE = 3, PRIKKER = 5;                                                       // så mange av dem som så det, og av tankene, det er plass til
constexpr uint32 SVAK = 0x8f9cc4, FIOLETT = 0xb48cff, JA = 0x8ff0b4, NEI = 0xff8a7c;

struct FMotiv { tegn::Motiv Motiv; const TCHAR* Bilde; double Skala; };
const FMotiv MOTIVER[] = {{tegn::Motiv::HvitFugl, TEXT("tegnfugl_hvit"), 0.36}, {tegn::Motiv::SvartFugl, TEXT("tegnfugl_svart"), 0.36}, {tegn::Motiv::DromBrann, TEXT("ild_m0"), 0.42}, {tegn::Motiv::DromTomtLager, TEXT("bytte_kiste"), 0.42}, {tegn::Motiv::DromGammelVenn, TEXT("hjerte"), 1.0}, {tegn::Motiv::DromLangtBord, TEXT("langbord_dekket"), 0.26}, {tegn::Motiv::IldUlv, TEXT("varsel_ulv0"), 0.15}, {tegn::Motiv::IldSverd, TEXT("varsel_sverd0"), 0.15}, {tegn::Motiv::IldTre, TEXT("varsel_tre0"), 0.15}};
static_assert(UE_ARRAY_COUNT(MOTIVER) == static_cast<int32>(tegn::Motiv::Antall));

const TCHAR* const TITLER[] = {TEXT("%s"), TEXT("A dream of %s"), TEXT("%s in the fire")}; // etter aand::Tegn

FString Ord(const char* T) { return UTF8_TO_TCHAR(T); }
FString Stor(FString T) { if (T.Len()) T[0] = FChar::ToUpper(T[0]); return T; }
aand::Tegn Tegnet1(int32 Motiv) { return static_cast<aand::Tegn>(static_cast<int>(tegn::Slaget(static_cast<tegn::Motiv>(Motiv)))); }
int32 Antallet(int32 Motiv) { int32 N = 0; for (const FMotiv& M : MOTIVER) N += Tegnet1(static_cast<int32>(M.Motiv)) == Tegnet1(Motiv); return N; }
int32 Forste(aand::Tegn T) { for (int32 I = 0; I < UE_ARRAY_COUNT(MOTIVER); ++I) if (Tegnet1(I) == T) return I; return 0; }
uint32 Tankefarge(const tegn::Tolkning& T) { const int P = T.poeng > 0 ? tegn::Peker(T.tanke, T.sak) : -1; return P == 1 ? JA : P == 0 ? NEI : SVAK; }
}

// ------------------------------------------------ hva det kan gjelde
// Reglene sier hvilke saker tegnene teller i nå (Bygd::Tegnsaker). En ny sak trenger bare en rad her
namespace { struct FSaktekst { const TCHAR* Spor; const TCHAR* Ja; const TCHAR* Nei; }; const FSaktekst SAKER[] = {{TEXT("Stand against %s?"), TEXT("ready"), TEXT("unsure")}, {TEXT("Peace with %s?"), TEXT("yes"), TEXT("no")}, {TEXT("Take in people from %s?"), TEXT("yes"), TEXT("no")}, {TEXT("Ally with %s?"), TEXT("yes"), TEXT("no")}, {TEXT("Trade every season with %s?"), TEXT("yes"), TEXT("no")}, {TEXT("Go and help %s?"), TEXT("go"), TEXT("stay")}, {TEXT("Go to war with %s?"), TEXT("yes"), TEXT("no")}, {TEXT("Keep the tribute from %s?"), TEXT("yes"), TEXT("no")}}; static_assert(UE_ARRAY_COUNT(SAKER) == avgjorelse::OM_BYER); }
void ASkog::Finnsaker() // den valgte følger med når listen endrer seg
{
	const avgjorelse::Spm For = Aand.Saker.IsValidIndex(Aand.Sak) ? Aand.Saker[Aand.Sak] : avgjorelse::Spm(); Aand.Saker.Reset(); for (const avgjorelse::Spm& S : Bygd.Tegnsaker()) Aand.Saker.Add(S);
	Aand.Sak = Aand.Saker.IndexOfByPredicate([&For](const avgjorelse::Spm& S) { return S.slag == For.slag && S.gjelder == For.gjelder; }); if (Aand.Sak < 0 && Aand.Saker.Num()) Aand.Sak = 0;
}
FString ASkog::Aandsak() const { return Aand.Saker.IsValidIndex(Aand.Sak) ? FString(SAKER[static_cast<int32>(Aand.Saker[Aand.Sak].slag)].Spor).Replace(TEXT("%s"), *Ord(Aand.Saker[Aand.Sak].navn.c_str())) : FString(TEXT("Nothing to decide")); }

void ASkog::Aapneaand()
{
	if (Apent == EPanel::Aand) { Apne(EPanel::Ingen); return; }
	Apne(EPanel::Aand); Aand.Regnet = -1.0; if (!Aand.bSendt) // en by som er på vei, haster mest, og så den som venter på svar
	{
		Aand.Sak = -1; Finnsaker(); const int32 I = Aand.Saker.IndexOfByPredicate([this](const avgjorelse::Spm& S) { return S.slag == avgjorelse::Slag::Allianse && S.gjelder.by == Bygd.allianser.tilbud; }); if (I >= 0 && Aand.Saker[0].slag != avgjorelse::Slag::Krig && Aand.Saker[0].slag != avgjorelse::Slag::Bistand) Aand.Sak = I;
	}
	StellAand(0.0);
}

// Regnes ut noen ganger i sekundet mens panelet er åpent, for alle i bygda blir spurt
void ASkog::StellAand(double Dt)
{
	if (Aand.Alder >= 0.0)
	{
		const double For = Aand.Alder; Aand.Alder += Dt;
		if (For < TENKER && Aand.Alder >= TENKER) { bool bTror = false; for (const tegn::Tolkning& T : Aand.Tanker) bTror |= T.poeng > 0; if (bTror) Lyd->Spill(ELyd::Tolket); }
		if (Aand.Alder > SYNES) Aand.Alder = -1.0;
	}
	if (Apent != EPanel::Aand) { if (Aand.bSendt && Aand.Alder < 0.0) Aand.bSendt = false; return; }
	if (Aand.bSendt || (Aand.Regnet >= 0.0 && Tid - Aand.Regnet < 0.4 && Tid >= Aand.Regnet)) return;
	Aand.Regnet = Tid; Finnsaker();
	const aand::Tegn T = Tegnet1(Aand.Motiv); std::vector<int> Ser = aand::Mulige(Bygd, T, aand::ALLE); Aand.Sovende.Reset(); if (T == aand::Tegn::Drom) for (const int Id : Ser) Aand.Sovende.Add(Id);
	if (!Aand.Sovende.Contains(Aand.Hvem)) Aand.Hvem = aand::ALLE; else Ser = {Aand.Hvem};
	Aand.Sjanser.Reset(); if (Aand.Sak < 0) { Aand.Ja = Aand.Nei = 0; Aand.Hinder = TEXT("No town to decide about yet"); return; }
	const avgjorelse::Spm S = Aand.Saker[Aand.Sak];
	Aand.Hinder = Ord(aand::Tekst(aand::Hindring(Bygd, T, Bygd::Saken(S.slag), Aand.Hvem))); const avgjorelse::Utfall U = Bygd.Stemmer(S.slag, S.gjelder.by); Aand.Ja = U.stemmer[1]; Aand.Nei = U.stemmer[0];
	if (Ser.empty()) for (const Folk& F : Bygd.folk) if (!F.barn) Ser.push_back(F.id); // ingen kan se det nå, men spilleren får vite hva de ville tenkt
	double Sum[static_cast<int32>(tegn::Tanke::Antall)] = {}; for (const int Id : Ser) for (const tegn::Sjanse& Q : Bygd.Tankene(static_cast<tegn::Motiv>(Aand.Motiv), S, Id)) Sum[static_cast<int32>(Q.tanke)] += Q.prosent;
	for (int32 I = 0; I < static_cast<int32>(tegn::Tanke::Antall); ++I) if (const int32 N = FMath::RoundToInt(Sum[I] / FMath::Max<size_t>(1, Ser.size())); N > 0) Aand.Sjanser.Add({static_cast<tegn::Tanke>(I), N});
	Aand.Sjanser.StableSort([](const tegn::Sjanse& A, const tegn::Sjanse& B) { return A.prosent > B.prosent; }); if (Aand.Sjanser.Num() > TANKENE) Aand.Sjanser.SetNum(TANKENE);
}

// ------------------------------------------------ hvor alt står
double ASkog::Aandtanker() const { return MOTIVENE + Antallet(Aand.Motiv) * (RADH + 3.0) + (Tegnet1(Aand.Motiv) == aand::Tegn::Drom ? RADH + 6.0 : 0.0) + 4.0; }
ASkog::FBoks ASkog::Aandboks() const
{
	const int32 N = Aand.Tanker.Num(); const double H = Aand.bSendt ? HVEM + 18.0 + FMath::Min(N, KORTENE) * KORTH + (N > KORTENE ? LINJE : 0.0) + 4.0 : Aandtanker() + 17.0 + TANKENE * LINJE + 6.0 + LINJE + 4.0;
	return {FVector2D(Flatebredde() - MARG - PB, MARG + DAGH + 8.0), FVector2D(PB, H + KNAPPH + INN)};
}
TArray<ASkog::FAandknapp> ASkog::Aandknapper() const
{
	TArray<FAandknapp> Ut; if (Apent != EPanel::Aand || bMeny || bKart || Stortre()) return Ut;
	const FBoks B = Aandboks(); const FVector2D H = B.Sted; const double Br = PB - 2.0 * INN, Bunnen = B.Str.Y - KNAPPH - INN;
	Ut.Add({Aand.bSendt ? AANDFERDIG : AANDSEND, {H + FVector2D(INN, Bunnen), FVector2D(Br, KNAPPH)}}); if (Aand.bSendt) return Ut;
	const auto Piler = [&](int32 Nr, double Y, double X) { Ut.Add({Nr, {H + FVector2D(X, Y), FVector2D(RADH, RADH)}}); Ut.Add({Nr + 1, {H + FVector2D(PB - INN - RADH, Y), FVector2D(RADH, RADH)}}); };
	if (Aand.Saker.Num() > 1) Piler(AANDBY, SAKEN - 3.0, PB - INN - 2.0 * RADH - 3.0);
	const double Fb = (Br - 8.0) / 3.0; for (int32 I = 0; I < 3; ++I) Ut.Add({AANDTEGN + I, {H + FVector2D(INN + I * (Fb + 4.0), FANENE), FVector2D(Fb, FANEH)}});
	const int32 Fra = Forste(Tegnet1(Aand.Motiv)), N = Antallet(Aand.Motiv); for (int32 I = 0; I < N; ++I) Ut.Add({AANDMOTIV + Fra + I, {H + FVector2D(INN, MOTIVENE + I * (RADH + 3.0)), FVector2D(Br, RADH)}});
	if (Tegnet1(Aand.Motiv) == aand::Tegn::Drom && Aand.Sovende.Num()) Piler(AANDHVEM, MOTIVENE + N * (RADH + 3.0) + 3.0, PB - INN - 2.0 * RADH - 3.0);
	return Ut;
}
int32 ASkog::AandUnder(FVector2D Skjerm) const { if (Apent != EPanel::Aand || PanelUnder(Skjerm) || MeldingUnder(Skjerm)) return -1; const FVector2D F = TilFlate(Skjerm); for (const FAandknapp& K : Aandknapper()) if (K.Boks.Har(F)) return K.Nr; return -1; }

// ------------------------------------------------ å velge og å sende
void ASkog::Aandklikk(int32 Nr)
{
	if (Nr == AANDSEND) { Sendtegnet(); return; }
	Lyd->Spill(ELyd::Klikk); Aand.Regnet = -1.0;
	if (Nr == AANDFERDIG) Aand.bSendt = false;
	else if (Nr == AANDBY || Nr == AANDBY + 1) { if (const int32 N = Aand.Saker.Num()) Aand.Sak = (FMath::Max(0, Aand.Sak) + (Nr == AANDBY ? N - 1 : 1)) % N; }
	else if (Nr == AANDHVEM || Nr == AANDHVEM + 1) { const int32 N = Aand.Sovende.Num() + 1, I = (Aand.Sovende.Find(Aand.Hvem) + 1 + (Nr == AANDHVEM ? N - 1 : 1)) % N; Aand.Hvem = I ? Aand.Sovende[I - 1] : aand::ALLE; } // den første er hvem som helst
	else if (Nr >= AANDMOTIV) Aand.Motiv = Nr - AANDMOTIV;
	else if (Nr >= AANDTEGN) Aand.Motiv = Forste(static_cast<aand::Tegn>(Nr - AANDTEGN));
	StellAand(0.0);
}

void ASkog::Sendtegnet()
{
	Aand.Regnet = -1.0; StellAand(0.0); if (!Aand.Hinder.IsEmpty() || Aand.Sak < 0) { Lyd->Spill(ELyd::Feil); return; } const avgjorelse::Spm S = Aand.Saker[Aand.Sak];
	const avgjorelse::Utfall For = Bygd.Stemmer(S.slag, S.gjelder.by); const Bygd::Tolket Svar = Bygd.SendTegn(static_cast<tegn::Motiv>(Aand.Motiv), S, Aand.Hvem); if (Svar.svar.nei != aand::Nei::Ingen || Svar.tanker.empty()) { Lyd->Spill(ELyd::Feil); return; }
	const avgjorelse::Utfall U = Bygd.Stemmer(S.slag, S.gjelder.by); Aand.Byttet.Reset(); for (const avgjorelse::Svar& Ny : U.svar) for (const avgjorelse::Svar& Q : For.svar) if (Ny.id == Q.id && Ny.valg != Q.valg) Aand.Byttet.Add(Ny.id, Ny.valg);
	Aand.Tanker.Reset(); for (const tegn::Tolkning& T : Svar.tanker) Aand.Tanker.Add(T); Aand.Tanker.StableSort([this](const tegn::Tolkning& A, const tegn::Tolkning& B) { const bool bA = Aand.Byttet.Contains(A.folk), bB = Aand.Byttet.Contains(B.folk); return bA != bB ? bA : A.poeng > B.poeng; }); // de som skiftet mening først, og så de det betydde mest for
	Aand.Ja = For.stemmer[1]; Aand.Nei = For.stemmer[0]; Aand.JaNa = U.stemmer[1]; Aand.NeiNa = U.stemmer[0]; Aand.bSendt = true; Aand.Alder = 0.0; Aand.Vist = Aand.Motiv;
	const int32 Forst = Svar.svar.saa[0]; const Folk* F = Bygd.Finn(Forst); const FVis* V = Vis.Find(Forst); Aand.Sted = V ? V->Sted : Hjem(); Aand.Ild = -1; double Opp = 0.0;
	switch (Tegnet1(Aand.Motiv))
	{
	case aand::Tegn::Fugl: // på bakken like ved den som så den først
	{
		const FIntPoint Q = Rute(Aand.Sted); double D = 1e9; FVector2D Best = Aand.Sted + FVector2D(R * 1.5, 0.0);
		for (int32 Y = -3; Y <= 3; ++Y) for (int32 X = -4; X <= 4; ++X) if (const double A = FMath::Abs(FVector2D(X, Y * 1.4).Size() - 2.0); A < D && (X || Y) && Bygd.Fri(Q.X + X, Q.Y + Y) && !Bygd.Paa(Q.X + X, Q.Y + Y)) { D = A; Best = (FVector2D(Q.X + X, Q.Y + Y) + 0.5) * R; }
		Aand.Sted = Best; Lyd->Spill(ELyd::TegnFugl); break;
	}
	case aand::Tegn::Drom: // over hodet, eller over taket når hen sover inne
	{
		const auto I1 = F ? Bygd.ting.find(F->plan.maal) : Bygd.ting.end(); const Ting* H = I1 != Bygd.ting.end() && I1->second.slag == Slag::Hus ? &I1->second : nullptr;
		Aand.Sted = H ? Husfot(*H) - FVector2D(0.0, 150.0) : Aand.Sted - FVector2D(0.0, 26.0); Aand.Drommer = V ? V->Figur : FString(); Aand.Annen = Aand.Drommer; int32 Best = MIN_int32; Opp = 60.0;
		if (F) for (const Folk& Q : Bygd.folk) if (Q.id != F->id && !Q.barn) if (const FVis* W = Vis.Find(Q.id)) { const auto I = F->person.kjente.find(Q.id); const int32 N = I == F->person.kjente.end() ? -1000 : I->second.tall; if (N > Best) { Best = N; Aand.Annen = W->Figur; } } // den hen liker best
		Lyd->Spill(ELyd::TegnDrom); break;
	}
	default:
	{
		double D = 1e18; const FVector2D Her = Aand.Sted; for (const int Id : Bygd.Alle(Slag::Baal)) if (const Ting& T = Bygd.ting.at(Id); !Slukket(T)) { const FVector2D Ild1 = FVector2D(T.x + 0.5, T.y + 0.5) * R; if (const double A = FVector2D::DistSquared(Ild1, Her); A < D) { D = A; Aand.Ild = Id; Aand.Sted = Ild1; } }
		Opp = 40.0; Lyd->Spill(ELyd::TegnIld); break;
	}
	}
	Folges = 0; Kameramal = Aand.Sted + FVector2D((PB + MARG) * 0.5 * Flateskala() / Zoommal, -Opp); // midt i det panelet ikke dekker
}

// ------------------------------------------------ på kartet
bool ASkog::Aandvarsel(int32 Id, FVector2D Fot)
{
	if (Aand.Alder < 0.0 || Aand.Ild != Id || Tegnet1(Aand.Vist) != aand::Tegn::Baal) return false;
	FAandbilde::FNaa N; N.P = P.Get(); N.Sted = Fot; N.Alder = Aand.Alder; N.Varer = SYNES; N.bVinter = Sno > 0.5; FAandbilde::Varsel(N, static_cast<FAandbilde::EVarsel>(Aand.Vist - Forste(aand::Tegn::Baal))); return true;
}
double ASkog::Aandlys(int32 Id) const { if (Aand.Alder < 0.0 || Aand.Ild != Id || Tegnet1(Aand.Vist) != aand::Tegn::Baal) return 0.0; FAandbilde::FNaa N; N.Alder = Aand.Alder; N.Varer = SYNES; return FAandbilde::Lyser(N); }
void ASkog::TegnAandtegn()
{
	if (Aand.Alder < 0.0) return; const aand::Tegn T = Tegnet1(Aand.Vist); const int32 Nr = Aand.Vist - Forste(T); FAandbilde::FNaa N; N.P = P.Get(); N.Sted = Aand.Sted; N.Alder = Aand.Alder; N.Varer = SYNES; N.Lys = Lys(Aand.Sted.X, Aand.Sted.Y); N.Fro = Rute(Aand.Sted).X; N.bVinter = Sno > 0.5;
	if (T == aand::Tegn::Fugl) FAandbilde::Fugl(N, static_cast<FAandbilde::EFugl>(Nr)); else if (T == aand::Tegn::Drom) FAandbilde::Drom(N, static_cast<FAandbilde::EDrom>(Nr), Aand.Drommer, Aand.Annen);
}
bool ASkog::Aandtenker() const { return Aand.Alder >= 0.0 && Aand.Alder < Aandnaar(FMath::Min(Aand.Tanker.Num(), KORTENE) - 1) + LESES && Tegnet1(Aand.Vist) != aand::Tegn::Drom; }
double ASkog::Aandnaar(int32 I) const { return TENKER + I * FMath::Min(TAKT, 6.0 / FMath::Max(1, FMath::Min(Aand.Tanker.Num(), KORTENE))); } // når den I-te har bestemt seg. De tar det etter tur, så det kan leses
// Det som står over en som så tegnet: først prikker mens hen tenker, og så tanken. Bare for dem som står i panelet, for ellers skjuler boblene det de ser på
bool ASkog::Aandtanke(int32 Id, FString& Ut, FLinearColor& Tone) const
{
	if (Aand.Alder < 1.5 || !Aandtenker()) return false;
	const int32 I = Aand.Tanker.IndexOfByPredicate([Id](const tegn::Tolkning& Q) { return Q.folk == Id; }); if (I < 0 || I >= KORTENE) return false; const tegn::Tolkning* T = &Aand.Tanker[I]; const double Naar1 = Aandnaar(I); if (Aand.Alder > Naar1 + LESES) return false;
	if (Aand.Alder < Naar1) { Ut = TEXT("..."); Tone = Farge(Krem); return true; }
	Ut = Ord(tegn::Tekst(T->tanke)); const uint32 C = Tankefarge(*T); Tone = Farge(C == SVAK ? static_cast<uint32>(Krem) : C); return true;
}

// ------------------------------------------------ panelet
void ASkog::TegnAand()
{
	if (Apent != EPanel::Aand) return;
	const FBoks B = Aandboks(); const FVector2D H = B.Sted; const double Br = PB - 2.0 * INN; const int32 Over = Dra == EDra::Ingen ? AandUnder(Mus) : -1; const FLinearColor Svak = Farge(SVAK), Sagt = Farge(FIOLETT);
	const TArray<FAandknapp> Knapper = Aandknapper(); const auto Finn = [&](int32 Nr) { const FAandknapp* K = Knapper.FindByPredicate([Nr](const FAandknapp& Q) { return Q.Nr == Nr; }); return K ? K->Boks : FBoks(); };
	const auto Kort = [&](FString T, double Rom) { if (P->Bredde(T) > Rom) { while (T.Len() && P->Bredde(T + TEXT("...")) > Rom) T.LeftChopInline(1); T += TEXT("..."); } return T; };
	const auto Rute1 = [&](FVector2D M, double S, const FLinearColor& C) { for (int32 I = 0; I < 4; ++I) { const double L = 2.0 * (I + 1) * S; for (const double Y : {-4.0 + I, 3.0 - I}) P->Flate(M + FVector2D(-L * 0.5, Y * S), FVector2D(L, S), C); } }; // en liten rute på høykant
	const auto Pil = [&](int32 Nr, bool bFram) { const FBoks K = Finn(Nr); if (K.Str.X <= 0.0) return; P->Panel(K.Sted, K.Str, Farge(Over == Nr ? 0x3a4f86 : Panelfarge), 0.0); for (int32 I = 0; I < 4; ++I) P->Flate(K.Sted + FVector2D(bFram ? 7.0 + I : 10.0 - I, 5.0 + I), FVector2D(1, 8.0 - 2.0 * I), Over == Nr ? FLinearColor::White : Farge(Krem)); };
	const avgjorelse::Slag Saken = Aand.Saker.IsValidIndex(Aand.Sak) ? Aand.Saker[Aand.Sak].slag : avgjorelse::Slag::Allianse; const FSaktekst& Svarene = SAKER[static_cast<int32>(Saken)];
	const auto Stemmer = [&](double Y, const TCHAR* Navnet, int32 Ja, int32 Nei, bool bSterk) // hvor mange som er for og imot nå
	{
		const double X = 58.0, L = Br - X; const int32 Alle = Ja + Nei; const float A = bSterk ? 1.0f : 0.55f; P->Tekst(Navnet, H + FVector2D(INN, Y + 1.0), bSterk ? FLinearColor::White : Svak); if (!Alle) { P->Flate(H + FVector2D(INN + X, Y), FVector2D(L, 14), Farge(Panelfarge)); return; }
		const double Jb = FMath::RoundToDouble(L * Ja / Alle); if (Ja) P->Flate(H + FVector2D(INN + X, Y), FVector2D(Jb, 14), Farge(JA, A)); if (Nei) P->Flate(H + FVector2D(INN + X + Jb, Y), FVector2D(L - Jb, 14), Farge(NEI, A));
		const auto Tall1 = [&](int32 N, const TCHAR* Hva, double Fra, double Bredt) { if (!N) return; const FString Lang = FString::Printf(TEXT("%d %s"), N, Hva), T = P->Bredde(Lang) + 6.0 < Bredt ? Lang : FString::FromInt(N); P->Tekst(T, H + FVector2D(INN + X + Fra + Bredt * 0.5, Y + 1.0), Farge(Morkt), 1.0, 0.5, false); }; Tall1(Ja, Svarene.Ja, 0.0, Jb); Tall1(Nei, Svarene.Nei, Jb, L - Jb);
	};
	const FString Navnet = Stor(FString(TITLER[static_cast<int32>(Tegnet1(Aand.Vist))]).Replace(TEXT("%s"), *Ord(tegn::Navn(static_cast<tegn::Motiv>(Aand.Vist))))); P->Panel(H, B.Str, Farge(Morkt, 0.94f), 2.0); Paneltopp(B, Aand.bSendt ? Navnet : FString(TEXT("Send a sign")), Farge(Gull), FString(), Aand.bSendt ? nullptr : TEXT("G"), 0.0);
	// innflytelsen, og det tegnet tar av den
	{
		const int32 N = Bygd.aand.konto.poeng, Pris = Aand.bSendt ? 0 : aand::Pris(Tegnet1(Aand.Motiv), Bygd::Saken(Saken)); const double X = 62.0, L = Br - X - 34.0, S = L / innflytelse::TAK; Rute1(H + FVector2D(INN + 4.0, 38.0), 1.0, Sagt); P->Tekst(TEXT("Influence"), H + FVector2D(INN + 12.0, 32), FLinearColor::White);
		P->Flate(H + FVector2D(INN + X, 35), FVector2D(L, 7), Farge(Panelfarge)); P->Flate(H + FVector2D(INN + X, 35), FVector2D(S * N, 7), Sagt); if (Pris && N >= Pris) P->Flate(H + FVector2D(INN + X + S * (N - Pris), 35), FVector2D(S * Pris, 7), Farge(Gull)); P->Tekst(FString::Printf(TEXT("%d/%d"), N, innflytelse::TAK), H + FVector2D(PB - INN, 32), Svak, 1.0, 1.0);
	}
	P->Tekst(Kort(Aandsak(), !Aand.bSendt && Aand.Saker.Num() > 1 ? Br - 2.0 * RADH - 9.0 : Br), H + FVector2D(INN, SAKEN + 2.0), Farge(Gull)); Pil(AANDBY, false); Pil(AANDBY + 1, true);
	if (Aand.bSendt)
	{
		const bool bVet = Aand.Alder < 0.0 || Aand.Alder >= Aandnaar(FMath::Min(Aand.Tanker.Num(), KORTENE) - 1); /* når alle har bestemt seg */ Stemmer(STEMMER, TEXT("Before"), Aand.Ja, Aand.Nei, !bVet); if (bVet) Stemmer(STEMMER + 16.0, TEXT("Now"), Aand.JaNa, Aand.NeiNa, true);
		P->Tekst(Tegnet1(Aand.Vist) == aand::Tegn::Drom ? TEXT("Who dreamt it") : TEXT("Who saw it"), H + FVector2D(INN, HVEM + 3.0), Farge(Gull)); P->Tekst(!bVet ? FString(TEXT("Fades in 8 days")) : !Aand.Byttet.Num() ? FString(TEXT("Nobody changed sides")) : FString::Printf(TEXT("%d changed sides"), Aand.Byttet.Num()), H + FVector2D(PB - INN, HVEM + 3.0), Svak, 1.0, 1.0); static_assert(tegn::BLEKNER == 8);
		for (int32 I = 0; I < FMath::Min(Aand.Tanker.Num(), KORTENE); ++I)
		{
			const tegn::Tolkning& T = Aand.Tanker[I]; const FVector2D K = H + FVector2D(INN, HVEM + 18.0 + I * KORTH); const bool bSagt = Aand.Alder < 0.0 || Aand.Alder >= Aandnaar(I); const int32* Ny = bSagt ? Aand.Byttet.Find(T.folk) : nullptr; const FLinearColor C = Farge(bSagt ? Tankefarge(T) : SVAK); P->Panel(K, FVector2D(Br, KORTH - 3.0), Farge(Panelfarge), 0.0); P->Flate(K + FVector2D(0, 2), FVector2D(2, KORTH - 7.0), C);
			if (const Folk* F = Den(T.folk)) { Ansikt(*F, K + FVector2D(6, 4), 20.0, Farge(0x3f5590)); P->Tekst(Ord(F->navn.c_str()), K + FVector2D(32, 3), FLinearColor::White); }
			if (Ny) P->Tekst(FString(TEXT("Now ")) + (*Ny == 1 ? Svarene.Ja : Svarene.Nei), K + FVector2D(Br - 7.0, 3), Farge(*Ny == 1 ? JA : NEI), 1.0, 1.0);
			P->Tekst(bSagt ? Kort(Ord(tegn::Tekst(T.tanke)), Br - 38.0) : FString(TEXT("Wonders what it means...")), K + FVector2D(32, 15), C);
		}
		if (const int32 N = Aand.Tanker.Num() - KORTENE; N > 0) P->Tekst(FString::Printf(TEXT("and %d more"), N), H + FVector2D(INN + 32.0, HVEM + 19.0 + KORTENE * KORTH), Svak);
		const FBoks K = Finn(AANDFERDIG); P->Panel(K.Sted, K.Str, Farge(Over == AANDFERDIG ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(TEXT("Another sign"), K.Sted + FVector2D(K.Str.X * 0.5, 6), FLinearColor::White, 1.0, 0.5); return;
	}
	Stemmer(STEMMER, TEXT("Today"), Aand.Ja, Aand.Nei, true);
	// slaget og prisen
	static const TCHAR* const Tegnene[] = {TEXT("Bird"), TEXT("Dream"), TEXT("Fire")}; const aand::Tegn Valgt1 = Tegnet1(Aand.Motiv);
	for (int32 I = 0; I < 3; ++I)
	{
		const FBoks K = Finn(AANDTEGN + I); const bool bPaa = static_cast<int32>(Valgt1) == I; const int32 Pris = aand::Pris(static_cast<aand::Tegn>(I), Bygd::Saken(Saken)); P->Panel(K.Sted, K.Str, Farge(bPaa ? static_cast<uint32>(Gull) : Over == AANDTEGN + I ? 0x3a4f86 : Panelfarge), 0.0); P->Tekst(Tegnene[I], K.Sted + FVector2D(K.Str.X * 0.5, 6), Farge(bPaa ? Morkt : Krem), 1.0, 0.5, !bPaa);
		for (int32 J = 0; J < Pris; ++J) Rute1(K.Sted + FVector2D(K.Str.X * 0.5 + (J - (Pris - 1) * 0.5) * 11.0, 26.0), 1.0, bPaa ? Farge(0x6a3fc0) : Sagt);
	}
	const int32 Fra = Forste(Valgt1), Ant = Antallet(Aand.Motiv);
	for (int32 I = Fra; I < Fra + Ant; ++I)
	{
		const FBoks K = Finn(AANDMOTIV + I); const bool bPaa = Aand.Motiv == I; P->Panel(K.Sted, K.Str, Farge(bPaa ? 0x3a4f86 : Over == AANDMOTIV + I ? 0x33457a : Panelfarge), 0.0); if (bPaa) P->Flate(K.Sted + FVector2D(0, 1), FVector2D(2, RADH - 2.0), Farge(Gull));
		const FVector2D M = K.Sted + FVector2D(15.0, RADH * 0.5); if (FCString::Strcmp(MOTIVER[I].Bilde, TEXT("hjerte")) == 0) Hjerte(M, MOTIVER[I].Skala); else { FStil S; S.Skala = FVector2D(MOTIVER[I].Skala, MOTIVER[I].Skala); P->Figur(MOTIVER[I].Bilde, M + FVector2D(0, 7), S); }
		P->Tekst(Stor(Ord(tegn::Navn(static_cast<tegn::Motiv>(I)))), K.Sted + FVector2D(30, 4), bPaa ? FLinearColor::White : Farge(Krem));
	}
	if (Valgt1 == aand::Tegn::Drom) { const double Y = MOTIVENE + Ant * (RADH + 3.0) + 3.0; const Folk* F = Aand.Hvem >= 0 ? Bygd.Finn(Aand.Hvem) : nullptr; P->Tekst(TEXT("Who dreams"), H + FVector2D(INN, Y + 5.0), Svak); P->Tekst(!Aand.Sovende.Num() ? FString(TEXT("Nobody")) : F ? Kort(Ord(F->navn.c_str()), 90.0) : FString(TEXT("Anyone")), H + FVector2D(PB - INN - (Aand.Sovende.Num() ? 2.0 * RADH + 9.0 : 0.0), Y + 5.0), FLinearColor::White, 1.0, 1.0); Pil(AANDHVEM, false); Pil(AANDHVEM + 1, true); }
	// det de kan komme til å tenke. Prikkene viser hvor sannsynlig det er, og er aldri et løfte
	const double Y = Aandtanker(); P->Flate(H + FVector2D(INN, Y - 1.0), FVector2D(Br, 1), Farge(0x3a4a78, 0.7f)); P->Tekst(TEXT("They may think"), H + FVector2D(INN, Y + 5.0), Farge(Gull)); P->Tekst(TEXT("How likely"), H + FVector2D(PB - INN, Y + 5.0), Svak, 1.0, 1.0);
	for (int32 I = 0; I < Aand.Sjanser.Num(); ++I)
	{
		const tegn::Sjanse& S = Aand.Sjanser[I]; const double Ry = Y + 19.0 + I * LINJE; const int32 Peker = tegn::Peker(S.tanke, Saken), N = FMath::Clamp(FMath::RoundToInt(S.prosent * PRIKKER / 100.0), 1, PRIKKER); const FLinearColor C = Farge(Peker == 1 ? JA : Peker == 0 ? NEI : SVAK);
		P->Tekst(Kort(Ord(tegn::Tekst(S.tanke)), Br - PRIKKER * 7.0 - 6.0), H + FVector2D(INN, Ry), C); for (int32 J = 0; J < PRIKKER; ++J) P->Flate(H + FVector2D(PB - INN - (PRIKKER - J) * 7.0 + 2.0, Ry + 2.0), FVector2D(5, 5), J < N ? C : Farge(Panelfarge));
	}
	const bool bKan = Aand.Hinder.IsEmpty(); const FBoks K = Finn(AANDSEND); P->Tekst(bKan ? FString(TEXT("They decide what it means")) : Aand.Hinder, H + FVector2D(INN, B.Str.Y - KNAPPH - INN - LINJE - 3.0), bKan ? Svak : Farge(NEI));
	P->Panel(K.Sted, K.Str, bKan ? (Over == AANDSEND ? Farge(Krem) : Farge(Gull)) : Farge(Panelfarge, 0.5f), 0.0); P->Tekst(TEXT("Send the sign"), K.Sted + FVector2D(K.Str.X * 0.5, 6), bKan ? Farge(Morkt) : Svak, 1.0, 0.5, !bKan);
}
