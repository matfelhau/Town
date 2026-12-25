// Det musa og tastene gir av oversikt: zoom mot musa, navn over alle, opplysninger om det man peker på, å følge en person, og merkene som viser målet
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr int32 GRAVENE = 1 << 30, FANGENE = 1 << 29; // graver og fanger har ikke noe nummer blant tingene, så de får sine egne
constexpr double VENTER = 0.3, PLINJE = 15.0; // så lenge musa må ligge stille før boksen kommer, og høyden på en linje i den
FString Prosent(int32 Del, int32 Av) { return FString::Printf(TEXT("%d%%"), FMath::Clamp(Del * 100 / FMath::Max(1, Av), 0, 100)); }
}

// ------------------------------------------------ zoom og følg
void ASkog::Zoomtil(double Ny)
{
	// det musa peker på, blir stående. Over et panel, eller mens en person følges, zoomer bildet mot midten
	const double Foer = Zoommal; Zoommal = Ny; if (bKart || Folges || PaaFlate(Mus)) return;
	const double Minst = FMath::Max(Vindu.X / ((Bygd.B + 2 * KANT) * R), Vindu.Y / ((Bygd.H + 2 * KANT) * R)), A = FMath::Max(Minst, Foer * Vindu.Y / 1080.0), B = FMath::Max(Minst, Ny * Vindu.Y / 1080.0); Kameramal += (Mus - Vindu * 0.5) * (1.0 / A - 1.0 / B);
}
bool ASkog::Alt() const { return bTest ? bTestalt : IsInputKeyDown(EKeys::LeftAlt) || IsInputKeyDown(EKeys::RightAlt); }
ASkog::FBoks ASkog::Folgknapp() const { return {Panelsted + FVector2D(Panelmaal().X - 106.0, 7.0), FVector2D(50.0, 18.0)}; } // til høyre for den er det plass til knappen for statistikken
bool ASkog::FolgUnder(FVector2D Skjerm) const { return Valgt && !Mange() && Folgknapp().Har(TilFlate(Skjerm)); }
void ASkog::Folg(int32 Id) { if (Filmfamilie(Id)) return; Folges = Id; Valgt = 0; Flere.Reset(); Apent = EPanel::Ingen; bFraListe = false; Lyd->Spill(ELyd::Klikk); }
void ASkog::StellPeking(double Dt)
{
	if (const FVis* V = Folges && Bygd.Finn(Folges) ? Vis.Find(Folges) : nullptr) Kameramal = V->Sted - FVector2D(0, 20); else Folges = 0;
	if (Bygd.maalnr != Visermal) Visermal = -1;
	// boksen kommer når musa har ligget stille på det samme en stund, og regnes ut på nytt to ganger i sekundet
	const int32 Fange = FangeUnder(Mus); const Ting* T = Fange >= 0 ? nullptr : Pekeling(); const int32 Grav = T || Fange >= 0 ? -1 : GravUnder(Mus), Id = Fange >= 0 ? FANGENE + Fange : T ? T->id : Grav >= 0 ? GRAVENE + Grav : 0; if (Id != Peketing) { Peketing = Id; Peketid = 0.0; Pekelinjer.Reset(); return; }
	if (!Id) return; const double Foer = Peketid; Peketid += Dt; if (Peketid >= VENTER && (Pekelinjer.IsEmpty() || FMath::FloorToInt(Foer * 2.0) != FMath::FloorToInt(Peketid * 2.0))) { if (Fange >= 0) Fangeboks(Fange); else if (T) Beskriv(*T); else Gravboks(Grav); }
}

// ------------------------------------------------ det man peker på
const Ting* ASkog::Pekeling() const
{
	if (Start > 0.0 || bMeny || bKart || Valgt || Dra != EDra::Ingen || Verktoy > EVerktoy::Velg || Mus.X < 0.0 || Fjerntid > 0.0 || Apent == EPanel::Tall || Nabotegning.Midt() || PaaFlate(Mus) || FolkUnder(Mus)) return nullptr;
	const FIntPoint Q = Maalrute(Mus); if (!Bygd.Kjent(Q.X, Q.Y)) return nullptr; const Ting* T = Bygd.Paa(Q.X, Q.Y); if (T && T->slag == Slag::Tomt && Apent == EPanel::Plass && Plassvalgt == T->id) return nullptr; if (T && (Hytte == T->id || (Apent == EPanel::Hus && Husid == T->id))) return nullptr; if (T && T->slag != Slag::Tre) return T; // panelet til plassen sier alt
	for (int32 I = 1; I < 3; ++I) if (const Ting* H = Bygd.Paa(Q.X, Q.Y + I); !T && H && Bygd::Vegger(H->slag)) return H; // taket står høyere enn ruten huset ligger på
	return nullptr; // et tre sier ingenting nytt, og står over nesten hele kartet. Cut-verktøyet viser hvor mye ved det gir
}
void ASkog::Beskriv(const Ting& T)
{
	Pekelinjer.Reset(); Peketone = Farge(Gull); const auto Si = [this](const TCHAR* Bilde, double Skala, const FString& S) { Pekelinjer.Add({Bilde, Skala, S}); };
	const auto Medjobb = [this](Jobb J) { TArray<FString> N; for (const Folk& F : Bygd.folk) if (!F.barn && F.jobb == J) N.Add(UTF8_TO_TCHAR(F.navn.c_str())); return N; };
	const auto Liste = [](const TArray<FString>& N) { FString S; const int32 Maks = N.Num() > 3 ? 2 : N.Num(); for (int32 I = 0; I < Maks; ++I) S += (I ? N.Num() == Maks && I == Maks - 1 ? TEXT(" and ") : TEXT(", ") : TEXT("")) + N[I]; return N.Num() > Maks ? S + FString::Printf(TEXT(" and %d more"), N.Num() - Maks) : S; };
	const auto Oppgradering = [&] { const gard::Trinn& N = Bygd.Trinnet(T.id); if (N.bygger) Si(TEXT("r_hammer"), 0.45, TEXT("Upgrade: ") + Prosent(Bygd.Trengs(T).arbeid - N.igjen, Bygd.Trengs(T).arbeid) + TEXT(" done")); else if (Bygd.HindringOpp(T.id) == Oppfeil::Ingen) Si(TEXT("r_hammer"), 0.45, TEXT("Click to upgrade it")); };
	switch (T.slag)
	{
	case Slag::Hus:
	{
		TArray<FString> Bor; for (const Folk& F : Bygd.folk) if (Bygd.Hjem(F) == T.id) Bor.Add(UTF8_TO_TCHAR(F.navn.c_str())); const husbygg::Hus& Hu = Bygd.Huset(T.id); const int32 Senger = husbygg::Senger(Hu), Fri = FMath::Max(0, Senger - Bor.Num()); const husbygg::Stand St = husbygg::Standen(Hu); Peketittel = TEXT("House"); if (St != husbygg::Stand::Helt) { Peketittel += St == husbygg::Stand::Lekk ? TEXT(", the roof leaks") : TEXT(", worn"); Peketone = Farge(0xff8a7c); }
		Si(TEXT("hjerte"), 0.8, Bor.IsEmpty() ? FString(TEXT("No family lives here yet")) : Liste(Bor) + (Bor.Num() == 1 ? TEXT(" lives here") : TEXT(" live here"))); Si(TEXT("hus"), 0.08, Fri ? FString::Printf(TEXT("%d of %d beds are free"), Fri, Senger) : FString(TEXT("All beds are taken"))); Si(Varefigur[VED], 0.6, FString::Printf(TEXT("Burns up to %d wood on a winter night"), husbygg::VedPerNatt(Hu)));
		if (const int32 Alt = husbygg::Koster(Hu, Hu.bygger).arbeid; Alt > 0) Si(TEXT("r_hammer"), 0.45, FString(UTF8_TO_TCHAR(husbygg::Tekst(Hu.bygger))) + TEXT(": ") + Prosent(Alt - Hu.igjen, Alt) + TEXT(" done")); else Si(TEXT("r_hammer"), 0.45, TEXT("Click to upgrade it")); break;
	}
	case Slag::Aaker:
	{
		const TArray<FString> B = Medjobb(Jobb::Dyrk); const FAvling& Av = Avlingen(T.avling); const bool bModen = T.mengde >= Bygd::Moden(T); Peketittel = !T.saadd ? FString(T.mengde == Bygd::STUBB ? TEXT("Harvested plot") : T.mengde == Bygd::VISNET ? TEXT("The frost killed this crop") : TEXT("Empty plot")) : bModen ? Av.Navn + FString(TEXT(", ready to harvest")) : Av.Navn + FString(TEXT(", ")) + Prosent(T.mengde, Bygd::Moden(T)) + TEXT(" grown"); if (T.saadd) Peketone = Farge(0x8ff0b4);
		if (T.saadd && !bModen) Si(TEXT("draape"), 0.8, Bygd.Tid() == Aarstid::Vinter ? TEXT("Too cold to grow") : T.vaat ? TEXT("Watered and growing") : TEXT("Dry. Needs water to grow")); if (T.saadd) Si(Av.Ikon, 0.42, FString::Printf(TEXT("Gives %d food when harvested"), avling::SLAG[T.avling].gir));
		if (!Valgt && !Aakeren()) Si(TEXT("r_hammer"), 0.45, TEXT("Click to choose what grows here"));
		Si(TEXT("r_kanne"), 0.45, B.IsEmpty() ? FString(TEXT("Nobody is a farmer yet")) : Liste(B) + (B.Num() == 1 ? TEXT(" is the farmer") : TEXT(" are farmers"))); break;
	}
	case Slag::Plante: Peketittel = TEXT("Planted tree"); Si(Varefigur[VED], 0.6, TEXT("Gives wood when it has grown")); break;
	case Slag::Berg: Peketittel = TEXT("Rock"); Si(Varefigur[STEIN], 0.6, FString::Printf(TEXT("%d stone left"), T.mengde)); break;
	case Slag::Lager: Peketittel = UTF8_TO_TCHAR(Bygd.Navnet(T)); for (const FVareslag& V : Varer) if (Kjent(V.Vare)) Si(Varefigur[V.Vare], 0.6, FString::Printf(TEXT("%s: %d of %d"), V.Navn, T.varer[V.Vare], Bygd.Rommer(T)) + (T.varer[V.Vare] >= Bygd.Rommer(T) ? TEXT(", full") : TEXT(""))); Oppgradering(); break;
	case Slag::Haug: Peketittel = TEXT("On the ground"); for (const FVareslag& V : Varer) if (T.varer[V.Vare]) Si(Varefigur[V.Vare], 0.6, FString::Printf(TEXT("%s: %d"), V.Navn, T.varer[V.Vare])); break;
	case Slag::Baal: Peketittel = TEXT("Campfire"); Si(Varefigur[VED], 0.6, TEXT("Warms people without a house in winter")); break;
	case Slag::Fakkel: Peketittel = TEXT("Torch"); Si(Varefigur[VED], 0.6, T.varme > 0 ? TEXT("Burning. Wolves stay out of the light") : TEXT("Lit at dusk for 1 wood. Keeps wolves away")); break;
	case Slag::Mur: case Slag::Port:
	{
		const bool bPort = T.slag == Slag::Port; const int32 Liv = Bygd.Murliv(T.id); Peketittel = bPort ? TEXT("Gate") : TEXT("Palisade"); if (Liv < tall::MUR_HEL) { Peketittel += TEXT(", ") + Prosent(Liv, tall::MUR_HEL) + TEXT(" left"); Peketone = Farge(0xffa060); }
		if (bPort) Si(TEXT("port"), 0.24, TEXT("Your people can always walk through")); else Si(TEXT("mur_10"), 0.3, TEXT("Raiders have to cut through it"));
		if (Bygd.Rives(T.id)) Si(TEXT("r_hammer"), 0.45, TEXT("Will be taken down")); else if (T.mengde) Si(TEXT("r_hammer"), 0.45, TEXT("Needs a builder to mend it")); break;
	}
	case Slag::Tomt: Peketittel = TEXT("Building site"); Si(TEXT("r_hammer"), 0.45, TEXT("Click to see what is missing")); break;
	default:
		if (const Arbeidsplass* A = Bygd::Plassen(T.slag)) { TArray<FString> N; for (const int Id : Bygd.Arbeidere(T.id)) N.Add(Navn(Id)); Peketittel = UTF8_TO_TCHAR(A->navn); const FYrke* Y = Yrke(A->jobb); Si(Y ? Y->Ikon : TEXT("r_hammer"), 0.45, N.IsEmpty() ? FString(TEXT("Nobody works here yet")) : Liste(N) + (N.Num() == 1 ? TEXT(" works here") : TEXT(" work here"))); if (const int32 Rom = Bygd.Folkeplass(T.id); N.Num() < Rom) Si(TEXT("hjerte"), 0.8, FString::Printf(TEXT("Room for %d more"), Rom - N.Num())); Oppgradering(); break; }
		Peketing = -1; // ikke noe å si om dette
	}
}

// ------------------------------------------------ merkene som viser målet
bool ASkog::MalUnder(FVector2D Skjerm) const { const FVector2D F = TilFlate(Skjerm); return Venstre.Y > TOPP && F.X >= MARG && F.X < MARG + Venstre.X && F.Y >= MARG + TOPP && F.Y < MARG + Venstre.Y; }
bool ASkog::Malmerker(TArray<FMerke>& Ut) const
{
	// den målet nevner, eller en ledig voksen når det ikke nevner noen. Er alt gjort, er det ingen merker igjen
	const auto Hvem = [this] { const Folk* Best = nullptr; for (const Folk& F : Bygd.folk) if (!F.barn) { if (!Best || (Best->jobb != Jobb::Ingen && F.jobb == Jobb::Ingen)) Best = &F; } return Best; };
	const auto Steder = [this](FVector2D Fra, TFunctionRef<bool(int32, int32)> Er) { FIntPoint Best(-1, -1); double D = 1e9; const FIntPoint C = Rute(Fra); for (int32 Y = FMath::Max(0, C.Y - 40); Y < FMath::Min(Bygd.H, C.Y + 40); ++Y) for (int32 X = FMath::Max(0, C.X - 40); X < FMath::Min(Bygd.B, C.X + 40); ++X) { const double A = FVector2D::Distance(FVector2D(X, Y), FVector2D(C)); if (A < D && Bygd.Kjent(X, Y) && Er(X, Y)) { D = A; Best = FIntPoint(X, Y); } } return Best; };
	const auto Er = [this](Slag S) { return [this, S](int32 X, int32 Y) { const Ting* T = Bygd.Paa(X, Y); return T && T->slag == S && !(S == Slag::Aaker && T->saadd); }; };
	const auto Person = [&](bool bNevnt, Jobb J, TFunctionRef<bool(int32, int32)> Hva)
	{
		const Folk* F = bNevnt ? Flinkest(J) : Hvem(); const FVis* V = F ? Vis.Find(F->id) : nullptr; if (!V || F->jobb == J) return; const FIntPoint Q = Steder(V->Sted, Hva); if (Valgt != F->id) Ut.Add({1, FraVerden(V->Sted - FVector2D(0, 56))}); if (Q.X < 0) return;
		const Ting* T = Bygd.Paa(Q.X, Q.Y); Ut.Add({2, FraVerden(T ? FVector2D((T->x + T->b * 0.5) * R, (T->y + T->h * 0.5) * R - (T->slag == Slag::Tre ? 24.0 : 14.0)) : FVector2D(Q.X + 0.5, Q.Y + 0.5) * R)});
	};
	const auto Bygning = [&](Slag S)
	{
		if (Dra == EDra::Bygg) return; int32 I = 0; while (I < UE_ARRAY_COUNT(Byggverk) - 1 && Byggverk[I].Slag != S) ++I; const auto Over = [](const FBoks& K) { return K.Sted + FVector2D(K.Str.X * 0.5, 2.0); };
		if (Apent != EPanel::Bygg) Ut.Add({1, Over(Byggknapp())}); else if (Byggfane != Byggverk[I].Fane) Ut.Add({2, Over(Byggboks(BYGGFANE + Byggverk[I].Fane))}); else Ut.Add({3, Byggboks(BYGGVERK + I).Sted + FVector2D(13, 28)}); /* i hjørnet av kortet, så fanen over kan leses */
	};
	switch (Bygd.maalnr)
	{
	case 0: Person(true, Jobb::Hogg, Er(Slag::Tre)); return true;
	case 1: Bygning(Slag::Aaker); return true;
	case 2: Person(true, Jobb::Dyrk, Er(Slag::Aaker)); return true;
	case 3: { for (const Folk& F : Bygd.folk) if (F.jobb == Jobb::Gruve) return true; Person(false, Jobb::Gruve, Er(Slag::Berg)); return true; }
	case 4: { bool bTomt = false; for (const int Id : Bygd.Alle(Slag::Tomt)) bTomt |= Bygd.ting.at(Id).blir == Slag::Hus; if (bTomt) Person(true, Jobb::Bygg, Er(Slag::Tomt)); else Bygning(Slag::Hus); return true; }
	case 5: Person(true, Jobb::Fiske, [this](int32 X, int32 Y) { return Bygd.JobbPaa(X, Y) == Jobb::Fiske; }); return true;
	default: return false; // resten av målene er ikke ett klikk
	}
}
void ASkog::Vismal()
{
	if (Bygd.maalnr >= bymaal::FORST) { const int32 For = Bygd.maalnr; Bygd.maalnr = bymaal::FORST + bymaal::Neste(Bygd, For + 1 - bymaal::FORST); Lyd->Spill(Bygd.maalnr == For ? ELyd::Feil : ELyd::Klikk); return; } // spilleren velger selv hvilken retning som står øverst
	TArray<FMerke> M; const bool bKan = Malmerker(M); Visermal = Visermal < 0 && bKan ? Bygd.maalnr : -1; Lyd->Spill(!bKan ? ELyd::Feil : Visermal < 0 ? ELyd::Slipp : ELyd::Klikk);
}

// ------------------------------------------------ tegningen
// Boksen står ved musa, helst under og til høyre, men aldri over tallene, dagen eller en melding
FVector2D ASkog::Pekested(FVector2D M, FVector2D Str) const
{
	TArray<FBoks> Opptatt = Meldeboks; Opptatt.Add({FVector2D(MARG, MARG), Venstre}); Opptatt.Add(Dagsted()); Opptatt.Add(Tallikon()); if (Vinterpanel()) Opptatt.Add({Vintersted(), FVector2D(VB, VH)});
	const auto Fritt = [&](FVector2D H) { for (const FBoks& O : Opptatt) if (O.Treffer({H, Str})) return false; return true; };
	const double X[] = {M.X + 14.0, M.X - 10.0 - Str.X}, Y[] = {M.Y + 12.0, M.Y - 8.0 - Str.Y}, Hoyrest = Flatebredde() - MARG - Str.X, Nederst = 540.0 - MARG - Str.Y;
	for (const double B : Y) for (const double A : X) if (A >= MARG && A <= Hoyrest && B >= MARG && B <= Nederst && Fritt(FVector2D(A, B))) return FVector2D(A, B);
	// ingen av hjørnene er ledige: rett under det som er i veien
	FVector2D H(X[0] <= Hoyrest ? X[0] : FMath::Max(MARG, X[1]), FMath::Clamp(Y[0], MARG, Nederst)); for (int32 I = 0; I < Opptatt.Num() && !Fritt(H); ++I) for (const FBoks& O : Opptatt) if (O.Treffer({H, Str})) H.Y = O.Sted.Y + O.Str.Y + 4.0; return H;
}

void ASkog::TegnPeking()
{
	// over raden med hint nederst, så varslene øverst er fri. Skjult når Esc lukker noe annet først
	const double B = Flatebredde(); if (Folges && !Valgt && !Hytta() && !Skolen() && !Kroen() && !Aakeren() && Apent == EPanel::Ingen && Dra == EDra::Ingen && !bKart) if (const FString N = Navn(Folges); !N.IsEmpty())
	{
		const FString S = TEXT("Following ") + N; const double Br = P->Bredde(S) + 78.0; const FVector2D H((B - Br) * 0.5, 540.0 - MARG - KH - 53.0); P->Panel(H, FVector2D(Br, 22), Farge(Morkt, 0.92f), 2.0); P->Tekst(S, H + FVector2D(10, 7), Farge(Krem)); P->Panel(H + FVector2D(Br - 62, 3), FVector2D(26, 16), Farge(Krem), 0.0); P->Tekst(TEXT("Esc"), H + FVector2D(Br - 49, 7), Farge(Morkt), 1.0, 0.5, false); P->Tekst(TEXT("stop"), H + FVector2D(Br - 9, 7), Farge(0x8f9cc4), 1.0, 1.0);
	}
	if (Peketid >= VENTER && Peketing > 0 && !Pekelinjer.IsEmpty())
	{
		double Br = P->Bredde(Peketittel); for (const FPekelinje& L : Pekelinjer) Br = FMath::Max(Br, P->Bredde(L.Tekst) + 20.0); const FVector2D Str(Br + 18.0, 21.0 + Pekelinjer.Num() * PLINJE + 3.0), H = Pekested(TilFlate(Mus), Str);
		P->Panel(H, Str, Farge(Morkt, 0.94f), 2.0); P->Tekst(Peketittel, H + FVector2D(9, 7), Peketone); for (int32 I = 0; I < Pekelinjer.Num(); ++I) { const FVector2D Q = H + FVector2D(9, 21.0 + I * PLINJE); if (Pekelinjer[I].Bilde == TEXT("hjerte")) Hjerte(Q + FVector2D(7, 5), 1.0); else Ikon(Pekelinjer[I].Bilde, Q + FVector2D(7, 5), Pekelinjer[I].Skala); P->Tekst(Pekelinjer[I].Tekst, Q + FVector2D(20, 1), Farge(Krem)); }
	}
	// merkene ligger øverst, så boksen aldri dekker dem
	if (Visermal >= 0 && !bKart)
	{
		TArray<FMerke> M; Malmerker(M); const double Hopp = 2.0 * FMath::Sin(Tid * 5.0);
		for (const FMerke& Q : M) { const FVector2D S(FMath::Clamp(Q.Sted.X, 14.0, B - 14.0), FMath::Clamp(Q.Sted.Y, MARG + 26.0, 530.0) + Hopp); P->Panel(S + FVector2D(-9, -25), FVector2D(18, 18), Farge(Gull), 2.0); for (int32 I = 0; I < 6; ++I) P->Flate(S + FVector2D(-6 + I, -7 + I), FVector2D(12 - 2 * I, 1), Farge(Gull)); P->Tekst(FString::FromInt(Q.Nr), S + FVector2D(0, -20), Farge(Morkt), 1.0, 0.5, false); }
	}
}
