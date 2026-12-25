#include "Spill.h"
#include "Utvikler.h"
#include "Lagring.h"
#include "Meny.h"
#include "Peker.h"
#include "Tegnehjelp.h"

#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Widgets/SLeafWidget.h"

using namespace gard;
using namespace tegning;

namespace
{
class SLerret : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SLerret) {}
		SLATE_ARGUMENT(ASkog*, Skog)
	SLATE_END_ARGS()
	void Construct(const FArguments& A) { Skog = A._Skog; SetVisibility(EVisibility::HitTestInvisible); ForceVolatile(true); }
	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(960.0, 540.0); }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Plass, const FSlateRect&, FSlateWindowElementList& Ut, int32 Lag, const FWidgetStyle&, bool) const override { ASkog* S = Skog.Get(); return S ? S->Tegn(Plass, Ut, Lag) : Lag; }
	TWeakObjectPtr<ASkog> Skog;
};
}

ASkogModus::ASkogModus() { PlayerControllerClass = ASkog::StaticClass(); DefaultPawnClass = nullptr; }
ASkog::ASkog() { bShowMouseCursor = true; PrimaryActorTick.bCanEverTick = true; Lyd = CreateDefaultSubobject<ULyd>(TEXT("Lyd")); }

void ASkog::BeginPlay()
{
	Super::BeginPlay();
	bTest = FParse::Param(FCommandLine::Get(), TEXT("Selvtest")); if (bTest && !FParse::Value(FCommandLine::Get(), TEXT("Bildemappe="), Bildemappe)) Bildemappe = FPaths::ProjectSavedDir() / TEXT("Bilder");
	P = NewObject<UPensel>(this); bool bBilder = P->Start(); const auto Deler = P->LesFolk(); bBilder &= Deler != nullptr; const bool bGamle = bTest && !FParse::Param(FCommandLine::Get(), TEXT("Forside")) && !FParse::Param(FCommandLine::Get(), TEXT("Byer")); if (!bGamle) Bygd::Deler = Deler; Lyd->Start(); if (!bTest) LesValg();
	Lyd->Forhold = [this](int32 A, int32 B) { const Folk* F = Bygd.Finn(A); return F ? static_cast<int32>(person::Til(F->person, B)) * 0.5f : 0.0f; }; // venner prater mykt, uvenner skarpt
	Lyd->Underlag = [this](int32 X, int32 Y) { return Underlaget(X, Y); }; // skrittene følger veien
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) { V->bDisableWorldRendering = true; Lerret = SNew(SLerret).Skog(this); V->AddViewportWidgetContent(Lerret.ToSharedRef(), 10); }
	FInputModeGameAndUI Modus; Modus.SetHideCursorDuringCapture(false); SetInputMode(Modus);
	if (bTest) { IFileManager::Get().DeleteDirectory(*Fil(TEXT("Saves")), false, true); IFileManager::Get().Delete(*Fil(TEXT("whatsnew_seen.txt")), false, false, true); } // testens egne, fra forrige kjøring
	Lagring = MakeShared<FLagring>(Fil(TEXT("Saves"))); Lagring->Tall = [this] { return Tall.Lagre(); }; if (!bTest) Lagring->HentGamle(FPaths::ProjectSavedDir());
	Utvikler = MakeShared<FUtvikler>(*this); Meny = MakeShared<FMeny>(*this); Musepeker = MakeShared<FPeker>(*this);
	// utviklerverktøyet, -Play og de fleste selvtestene går rett inn i en bygd
	if (const TCHAR* L = FCommandLine::Get(); bTest ? !FParse::Param(L, TEXT("Forside")) : FParse::Param(L, TEXT("Dev")) || FCString::Stristr(L, TEXT("DevRun=")) || FParse::Param(L, TEXT("Play")))
	{
		bool bFant = false; if (!bTest) for (const FLagret& G : Lagring->Alle()) if (G.Kan()) if (const arkiv::Svar Q = Lagring->Hent(G.Fil, Bygd); Q == arkiv::Svar::Hel || Q == arkiv::Svar::Reserve) { bFant = true; break; }
		if (bFant) { Nullstill(false); LesTall(); bSpiller = true; } else NyttSpill();
	}
	else Meny->TilForsiden();
	if (bGamle) { Bygd::Deler = Deler; Bygd.Last(Bygd.Lagre()); } // testen kjenner de fire første på navnet, så de er de gamle, tegnet på den nye måten
	if (bTest) { LagTest(); Sjekk(TEXT("alle bilder finnes"), bBilder); }
}

void ASkog::EndPlay(const EEndPlayReason::Type Grunn)
{
	if (Utvikler) Utvikler->Slutt();
	Musepeker.Reset();
	Lagre();
	if (UGameViewportClient* V = GetWorld()->GetGameViewport(); V && Lerret) V->RemoveViewportWidgetContent(Lerret.ToSharedRef());
	Lerret.Reset(); Super::EndPlay(Grunn);
}

// Testen slår av bTest når den er ferdig, så her spørres det om hvordan spillet ble startet: testen skal aldri skrive over spillerens bygd
FString ASkog::Fil(const TCHAR* Navn) const { return (FParse::Param(FCommandLine::Get(), TEXT("Selvtest")) ? Bildemappe : FPaths::ProjectSavedDir()) / (Utvikler ? Utvikler->Filnavn(Navn) : FString(Navn)); } // en prøvebygd har sine egne filer
bool ASkog::Lagre(bool bBak)
{
	if (Utvikler && Utvikler->Prove()) return FFileHelper::SaveStringToFile(UTF8_TO_TCHAR(Bygd.Lagre().c_str()), *Fil(TEXT("skogen.txt")));
	if (!bSpiller || !Bygd.tikk) return true; // før første tikk er det ingenting å ta vare på
	if (bBak) { Lagring->Selvbak(Bygd); return true; }
	return Lagring->Selv(Bygd);
}
// Alt på én linje: hovedstyrke og stille, så styrke og av for musikk, stemmer og lyder, så autolagring og vinduet. En gammel fil har bare de to første tallene
void ASkog::LagreValg()
{
	FString T = FString::Printf(TEXT("%d %d"), FMath::RoundToInt(Lyd->Volum * 10.0f), Lyd->bStille ? 1 : 0); for (const ULyd::FDel* D : {&Lyd->Musikk, &Lyd->Tale, &Lyd->Effekter}) T += FString::Printf(TEXT(" %d %d"), FMath::RoundToInt(D->Volum * 10.0f), D->bAv ? 1 : 0);
	FFileHelper::SaveStringToFile(T + FString::Printf(TEXT(" %d %d %d %d"), Autodager, Vindusvalg.X, Vindusvalg.Y, bFilm ? 1 : 0), *Fil(TEXT("lyd.txt")));
}
void ASkog::LesValg()
{
	FString T; TArray<FString> O; if (!FFileHelper::LoadFileToString(T, *Fil(TEXT("lyd.txt")), FFileHelper::EHashOptions::None, FILEREAD_Silent)) return; T.ParseIntoArrayWS(O);
	const auto Verdi = [&O](int32 I, int32 Ellers) { return O.IsValidIndex(I) && O[I].IsNumeric() ? FCString::Atoi(*O[I]) : Ellers; }; const auto Styrke = [&](int32 I) { return FMath::Clamp(Verdi(I, 10), 1, 10) / 10.0f; };
	Lyd->Volum = Styrke(0); Lyd->bStille = Verdi(1, 0) != 0; int32 I = 2; for (ULyd::FDel* D : {&Lyd->Musikk, &Lyd->Tale, &Lyd->Effekter}) { D->Volum = Styrke(I); D->bAv = Verdi(I + 1, 0) != 0; I += 2; }
	Autodager = FMath::Clamp(Verdi(8, 1), 0, 10); Vindusvalg = FIntPoint(FMath::Clamp(Verdi(9, 1280), 960, 7680), FMath::Clamp(Verdi(10, 720), 540, 4320)); bFilm = Verdi(11, 1) != 0;
}

void ASkog::NyttSpill(gard::Vanskelighet Vinter)
{
	Bygd.NyVerden(bTest ? 7u : static_cast<uint32>(FDateTime::Now().GetTicks() / 10000), gard::Bygd::STOR); Bygd.vanskelighet = Vinter; Nullstill(true); bSpiller = true;
}
void ASkog::LesTall() { Slektsnokkel = FIntVector(-1, -1, -1); Tall.Last(Lagring->Sisttall, Bygd, Bygd.teller); }
void ASkog::Nullstill(bool bAapning)
{
	Lyd->Nullstill(); Praten.Nullstill(); Bygd.bynytt.clear(); Nabotegning.Lukk(); Byfolk.Reset(); Leirdag = Fangedag = Kartby = -1; Aand = FAand(); Vis.Reset(); Daglig = FDagligbilde(); Krig.Nullstill(); Lagerbrann.Nullstill(); Bytrinnet.Nullstill(); Brygga.Nullstill(); Slaget = nullptr; Krigvarsel = 0; Fnugg.Reset(); Fall.Reset(); Oppsprett.Reset(); Meldinger.Reset(); Siste.Reset(); Bygd.hendelser.clear(); Tall.Start(Bygd, Bygd.teller); Sno = Bygd.Tid() == Aarstid::Vinter; Skygger.Tom(); Taaken.Tom(); Sloret.Tom(); Lysner.Reset(); bKart = false; FinnKjentland();
	Start = bAapning ? Startlengde : 0.0; Rest = 0.0; Fart = 1; Dagvist = Lagretdag = Bygd.Dag(); Dra = EDra::Ingen; Verktoy = EVerktoy::Ingen; Valgt = Sistvist = Folges = 0; Visermal = -1; Apent = EPanel::Ingen; bFraListe = bBaerer = false; Fjerntid = 0.0; Veidag = -1; Vegonske = Bruonske = {}; Bryggedag = -1; Bryggerad = 0; Bryggeonske = {}; Bryggetid = 0.0;
	Kamera = Kameramal = Hjem(); Klipp.Nullstill(); Filmhvile = Filmmorke = 0.0; bFilmbytt = false; Filmdag = -1; Filmfart = FVector2D::ZeroVector; Filmmus = Mus;
	Zoom = bAapning ? 4.0 : UTSIKT; Zoommal = UTSIKT; SeEtterEndringer();
}

// ------------------------------------------------ hvert bilde
void ASkog::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) { V->GetViewportSize(Vindu); FVector2D M; if (!bTest && V->GetMousePosition(M)) Mus = M; }
	const double Dt = FMath::Min(DeltaTime, 0.1f); if (bTest) { Bildetid.Add(DeltaTime); KjorTest(Dt); }
	Meny->Steg(DeltaTime); Oppdater(Dt); Musepeker->Steg();
}

void ASkog::Oppdater(double Dt)
{
	Tid += Dt; if (Start > 0.0) Start = FMath::Max(0.0, Start - Dt);
	if (!bMeny && Start <= 0.0)
	{
		const FTidtaker T(Utvikler ? &Utvikler->Maaler : nullptr, EDel::Regler); Rest += Dt * TIKK * Fart; int32 Vern = 0;
		while (Rest >= 1.0 && ++Vern < 200) { Rest -= 1.0; Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); }
		if (Vern >= 200) Rest = 0.0;
	}
	if (Utvikler) Utvikler->Steg(Dt);
	{ const FTidtaker T(Utvikler ? &Utvikler->Maaler : nullptr, EDel::Endringer); SeEtterEndringer(); }
	LesHendelser(); MeldStille(); LesBynytt(); StellVeionsker(); StellBryggeonske(); StellMeldinger(Dt); StellKrig(Dt); Krig.Steg(Krigen(bMeny ? 0.0 : Dt * FMath::Min(Fart, 4))); Bygd.strid.slag.hendelser.clear();
	Sno = FMath::FInterpConstantTo(Sno, Bygd.Tid() == Aarstid::Vinter ? 1.0 : 0.0, Dt, bMeny ? 0.0 : 0.25 * FMath::Min(Fart, 4)); if (Sno < 0.001) Sno = 0.0;
	if (Lagring->Feilet()) { Meld({Lagring->Feil, nullptr, Farge(0xff8a7c), 0.0, true}); Lagretdag = Dagvist - Autodager; } // prøver igjen neste dag
	if (Bygd.Dag() != Dagvist) { Dagvist = Bygd.Dag(); const bool bTid = Dagvist < Lagretdag || (Autodager && Dagvist - Lagretdag >= Autodager); if (bTid) Lagretdag = Dagvist; if (bTid && !Lagre(true)) Meld({TEXT("Could not save the test town"), nullptr, Farge(0xff8a7c), 0.0, true}); Lyd->Spill(ELyd::NyDag, 0.6f); }

	// kamera: dra i bakken, piltaster eller WASD, og hjulet for å komme nærmere. Det står stille til teksten i åpningen er borte
	const auto Nede = [this](const FKey& A, const FKey& B) { return IsInputKeyDown(A) || IsInputKeyDown(B) ? 1.0 : 0.0; };
	const FVector2D Piler = bTest ? Testpiler : FVector2D(Nede(EKeys::D, EKeys::Right) - Nede(EKeys::A, EKeys::Left), Nede(EKeys::S, EKeys::Down) - Nede(EKeys::W, EKeys::Up));
	if (!bMeny && Start <= 0.0 && (Piler.X != 0.0 || Piler.Y != 0.0)) { Kameramal += Piler * (900.0 * Dt / Zoom * 1.5); Folges = 0; const FVector2D Dit = Kameramal; Filmstopp(); Kameramal = Dit; } // den som flytter bildet selv, slutter å følge
	StellPeking(Dt); StellRasjoner(); StellAand(Dt); StellSaker(); StellFilm(Dt);
	if (Dra == EDra::Tre) { Flytttre(TilFlate(Mus) - TilFlate(Dragsted)); Dragsted = Mus; }
	if (Dra == EDra::Kart) { Folges = 0; Kameramal -= (Mus - Dragsted) / Zoom; Kamera = Kameramal; Dragsted = Mus; }
	// kameraet stopper når det kjente landet er på vei ut av bildet, og ved kanten av kartet. Er vinduet bredere enn hele skogen, stopper zoomen i stedet
	UtvidKjentland(); const FVector2D Land(Bygd.B * R, Bygd.H * R); const double Minst = FMath::Max(Vindu.X / (Land.X + 2 * KANT * R), Vindu.Y / (Land.Y + 2 * KANT * R)), Zoomet = FMath::Max(Minst, Zoommal * Vindu.Y / 1080.0);
	const auto Innenfor = [&](FVector2D K, double Z) { const auto En = [&](double V, double L, double Halv) { const double Ut = FMath::Max(0.0, Halv - KANT * R); return Ut * 2.0 >= L ? L * 0.5 : FMath::Clamp(V, Ut, L - Ut); }; return FVector2D(En(K.X, Land.X, Vindu.X * 0.5 / Z), En(K.Y, Land.Y, Vindu.Y * 0.5 / Z)); };
	Zoom = FMath::Max(Minst, FMath::Lerp(Zoom, Zoomet, 1.0 - FMath::Exp(-(Start > 0.0 ? 0.6 : 9.0) * Dt)));
	Kameramal = Innenfor(VedKjent(Kameramal, Zoomet), Zoomet); if (Dra == EDra::Kart) Kamera = Kameramal; Kamera = Innenfor(FMath::Lerp(Kamera, Kameramal, 1.0 - FMath::Exp(-10.0 * Dt)), Zoom);
	if (bNede && !bKart && Dra == EDra::Ingen && FVector2D::Distance(Mus, Trykket) > 6.0 && Start <= 0.0)
	{
		Dragsted = Trykket;
		if (Stortre()) { if (Treet(Trykket)) Dra = EDra::Tre; }
		else if (const int32 V = PanelUnder(Trykket) || bMeny ? -1 : ByggUnder(Trykket); V >= BYGGVERK) Loft(V);
		else if (!PaaFlate(Trykket)) Dra = Verktoy == EVerktoy::Velg || (Skift() && Verktoy == EVerktoy::Ingen) ? EDra::Velg : Verktoy != EVerktoy::Ingen ? EDra::Omraade : EDra::Kart;
	}
	Paneltid += Dt; if (Kompakt()) Panelsted = Kompaktplass(); else if (Valgt) Panelsted.Y = FMath::Min(Panelsted.Y, 540.0 - MARG - KH - 8.0 - Panelmaal().Y); /* kortet vokser når personen lærer noe mens det er åpent */ Fjerntid = FMath::Max(0.0, Fjerntid - Dt); if (Valgt && !Bygd.Finn(Valgt)) Valgt = 0; Flere.RemoveAll([this](int32 Id) { return !Bygd.Finn(Id); }); if (!Valgt) Flere.Reset(); else if (Flere.Num() && !Flere.Contains(Valgt)) Valgt = Flere[0]; if (Valgt || Apent != EPanel::Ingen || Dra == EDra::Bygg || (!Hytta() && !Skolen() && !Kroen() && !Aakeren())) Hytte = 0;
	if (FHusdata D; Apent == EPanel::Hus && !Husdata(Husid, D)) Apent = EPanel::Ingen;
	if ((Apent == EPanel::Plass && !Plassen()) || (Apent == EPanel::Stille && Stillefolk().IsEmpty())) Apent = EPanel::Ingen; if (Apent == EPanel::Folk && Kortrad()) Apent = EPanel::Ingen;
	Maal = Valgt && !Barn(Valgt) && Dra == EDra::Ingen && !PaaFlate(Mus) && !FolkUnder(Mus) ? Maalrute(Mus) : FIntPoint(-1, -1);

	// folk glir mellom rutene, og blir litt klemt når de lander
	++Bildenr; for (const Folk& F : Bygd.folk)
	{
		FVis& V = Vis.FindOrAdd(F.id); const double K = F.steg > 0 ? FMath::Clamp(1.0 - (F.steg - Rest) / FMath::Max(1, F.stegAlt), 0.0, 1.0) : 0.0;
		const FVector2D Ny((F.x + (F.tx - F.x) * K + 0.5) * R, (F.y + (F.ty - F.y) * K + 0.8) * R);
		if (F.steg > 0 && F.tx != F.x) V.bSpeil = F.tx < F.x;
		if (V.Figur.IsEmpty()) V.Sted = Ny; if (!Bygd::Deler) V.Figur = UTF8_TO_TCHAR(F.figur.c_str()); else if (V.Figur.IsEmpty() || (Bildenr + F.id) % 16 == 0) V.Figur = P->Person(Bygd.Klaer(F)); // klærne følger jobben, alderen og årstiden. Barn får en ny figur når de blir voksne
		const bool bSover = F.plan.gjor == Gjor::Sov && F.bane.empty() && F.steg == 0; if (V.bSov && !bSover) V.Vaakn = 1.3 + 0.5 * Slump(F.id, 4); V.bSov = bSover; if (F.steg == 0) V.Vaakn = FMath::Max(0.0, V.Vaakn - Dt); else V.Vaakn = 0.0;
		if (F.plan.gjor == Gjor::Dekk && F.plan.begynt && F.steg == 0)
		{
			// bare det som har en lyd: vask, og døra på utedoen. Prat hører lyden selv
			if (F.plan.behov == static_cast<int>(behov::Slag::Vask)) Lyd->Hverdag(F.id, EHverdag::Vasker, FVector2D(F.x, F.y)); else if (F.plan.behov == static_cast<int>(behov::Slag::Do) && F.plan.hvor == static_cast<int>(behov::Sted::Utedo)) Lyd->Hverdag(F.id, EHverdag::Do, FVector2D(F.x, F.y));
		}
		V.Sted = Ny + Brygga.Utpaa(F) * R; if (const Ting* T = Taarnet(F)) V.Sted = Taarnplass(*T, F); V.Hopp += Dt * Fart * (F.steg > 0 ? 44.0 / FMath::Max(1, F.stegAlt) : 0.0);
		if ((F.plan.gjor == Gjor::Ingenting || F.plan.gjor == Gjor::Dekk) && F.steg == 0 && F.bane.empty())
		{
			// ser på den man prater med, mot bålet, eller litt rundt seg
			if (F.fritid == Fritid::Prat) { if (const FVis* M = Vis.Find(F.med)) V.bSpeil = M->Sted.X < Ny.X; }
			else if (F.fritid == Fritid::Sitt) { for (const FLampe& L : Lamper) if (L.Radius > 200.0) V.bSpeil = L.Sted.X < Ny.X; }
			else if (F.fritid == Fritid::Staa) V.bSpeil = Slump(static_cast<int32>(Tid / 2.6 + F.id * 0.31), F.id) > 0.5;
		}
		if (F.plan.gjor == Gjor::Spis && F.plan.begynt && FMath::FRand() < Dt * 6.0) Stov(Ny - FVector2D(0, 28), TEXT("prikk"), 1, Farge(0xa8e8c0), 24, 160); V.Sprett = FMath::Max(0.0, V.Sprett - Dt * 3.0);
		const double Naer = FMath::Clamp(1.0 - FVector2D::Distance(Ny, Kamera) / 700.0, 0.0, 1.0); // hvor godt det personen gjør, høres
		if (F.antall > V.Antall) { Oppsprett.Add({Ny - FVector2D(0, 52), FString::Printf(TEXT("+%d"), F.antall - V.Antall), F.vare, 0.0}); Lyd->Spill(ELyd::Plukk, 0.5f * Naer); }
		else if (F.antall < V.Antall && F.plan.gjor != Gjor::Arbeid) Lyd->Spill(ELyd::Slipp, 0.35f * Naer);
		V.Antall = F.antall;
		// slagene i arbeidet: flis, stein, sprut og jord
		if (F.plan.gjor == Gjor::Arbeid && F.plan.begynt && Fart > 0 && !bMeny)
		{
			const double Slag1 = FMath::Fmod(Tid * 1.7 + F.id * 0.37, 1.0), Slag0 = FMath::Fmod((Tid - Dt) * 1.7 + F.id * 0.37, 1.0);
			if (Slag1 < Slag0)
			{
				auto I = Bygd.ting.find(F.plan.maal); const FVector2D M = I == Bygd.ting.end() ? Ny : FVector2D(I->second.x + I->second.b * 0.5, I->second.y + I->second.h * 0.8) * R; if (I != Bygd.ting.end() && FMath::Abs(M.X - Ny.X) > 4.0) V.bSpeil = M.X < Ny.X;
				switch (F.plan.jobb)
				{
				case Jobb::Hogg: Stov(M - FVector2D(0, 18), TEXT("prikk"), 5, Farge(0xe8b46a), 70, 260); Stov(M - FVector2D(0, 80), TEXT("blad"), 3, Farge(0x8ccc48), 26, 26); Lyd->Spill(ELyd::Hogg, 0.5f * Naer); break;
				case Jobb::Gruve: Stov(M - FVector2D(0, 20), TEXT("prikk"), 6, Farge(0xc9d6e0), 80, 280); Lyd->Spill(I != Bygd.ting.end() && I->second.slag == Slag::Gruvehus ? ELyd::Gruvehakke : ELyd::Hakke, 0.6f * Naer); break;
				case Jobb::Fiske: { auto Vann = [&](int32 X, int32 Y) { return X >= 0 && Y >= 0 && X < Bygd.B && Y < Bygd.H && (Landet(X, Y) & FLand::VANN); }; V.bSpeil = !Vann(F.x + 1, F.y) && Vann(F.x - 1, F.y); Stov(V.Sted + FVector2D(V.bSpeil ? -36 : 36, -4), TEXT("prikk"), 4, Farge(0xc8f4f0), 34, 160); Lyd->Spill(ELyd::Plask, 0.5f * Naer); break; }
				case Jobb::Dyrk: Stov(M, TEXT("prikk"), 4, Farge(0x9c6a44), 36, 200); Lyd->Spill(ELyd::Grav, 0.5f * Naer); break;
				case Jobb::Bygg: Stov(M - FVector2D(0, 10), TEXT("prikk"), 5, Farge(0xffd890), 60, 240); if (!LeggerStein(F)) Lyd->Spill(ELyd::Hamre, 0.5f * Naer); else if ((static_cast<int32>(Tid * 1.7 + F.id * 0.37) & 1) == 0) Lyd->Spill(ELyd::Brostein, 0.5f * Naer); break; // hver stein er to bank, så den kommer annethvert slag
				case Jobb::Smi: Stov(M - FVector2D(0, 16), TEXT("prikk"), 5, Farge(0xffb23c), 70, 240); Lyd->Spill(static_cast<int32>(Tid * 1.7) % 6 == 5 ? ELyd::Blasebelg : ELyd::Ambolt, 0.5f * Naer); if (I != Bygd.ting.end()) Stov(FVector2D((I->second.x + I->second.b * 0.5) * R + 55.0, (I->second.y + I->second.h) * R - 146.0), TEXT("poff"), 1, Farge(0x9aa4bc, 0.6f), 10, -40); break; // gnister, og røyk fra pipa
				case Jobb::Sank: Lyd->Spill(ELyd::Kurv, 0.5f * Naer); break;
				case Jobb::Skog: if (F.plan.sted >= 0) { Stov(Ny, TEXT("prikk"), 4, Farge(0x9c6a44), 36, 200); Lyd->Spill(ELyd::Planting, 0.5f * Naer); } else { Stov(M - FVector2D(0, 18), TEXT("prikk"), 5, Farge(0xe8b46a), 70, 260); Lyd->Spill(ELyd::Hogg, 0.5f * Naer); } break;
				default: break;
				}
			}
		}
	}
	for (FFnugg& F : Fnugg) { F.Liv -= Dt; F.Fart.Y += F.Tyngde * Dt; F.Sted += F.Fart * Dt; }
	Fnugg.RemoveAllSwap([](const FFnugg& F) { return F.Liv <= 0.0; }); for (FOppsprett& O : Oppsprett) O.Tid += Dt; Oppsprett.RemoveAll([](const FOppsprett& O) { return O.Tid > 1.3; });
	for (int32 I = Fall.Num() - 1; I >= 0; --I)
	{
		Fall[I].Tid += Dt; if (Fall[I].Tid < 1.15) continue;
		const FVector2D S = Fall[I].Sted; for (int32 K = 0; K < 5; ++K) Stov(S + FVector2D(Fall[I].Vei * (30 + K * 15), -4), TEXT("blad"), 5, K % 2 ? Farge(0x8ccc48) : Farge(0x2a8450), 70, 60); Stov(S + FVector2D(Fall[I].Vei * 60, 0), TEXT("poff"), 7, Farge(0xd8e8c8, 0.7f), 50, -10); Lyd->Spill(ELyd::Trefall, 0.8f * FMath::Clamp(1.0 - FVector2D::Distance(S, Kamera) / 700.0, 0.0, 1.0)); Fall.RemoveAt(I);
	}
	// blader som daler og ildfluer om natten
	if (FMath::FRand() < Dt * 5.0 * (1.0 - Sno)) { const FVector2D S = Kamera + FVector2D(FMath::FRandRange(-0.6, 0.6) * Vindu.X, -0.6 * Vindu.Y) / Zoom; Fnugg.Add({S, FVector2D(FMath::FRandRange(-24.0, -6.0), FMath::FRandRange(18.0, 32.0)), 14.0, 14.0, FMath::FRandRange(-90.0, 90.0), 0.0, 1.0, FMath::RandBool() ? Farge(0xfcd04a) : Farge(0x8ccc48), TEXT("blad")}); }
	for (const FLampe& L : Lamper) if (L.Radius > 200.0 && FMath::FRand() < Dt * 7.0) Fnugg.Add({L.Sted + FVector2D(FMath::FRandRange(-6.0, 6.0), -14.0), FVector2D(FMath::FRandRange(-8.0, 8.0), FMath::FRandRange(-46.0, -26.0)), 1.2, 1.2, 0.0, 0.0, 0.7, Farge(0xffb23c), TEXT("prikk")});
	// lyset slipper langsomt inn der trærne er borte
	for (auto I = Lysner.CreateIterator(); I; ++I) { float& S = Skygger.Naa[*I]; const float Dit = Skygger.Mal[*I]; S += (Dit - S) * static_cast<float>(1.0 - FMath::Exp(-1.6 * Dt)); if (FMath::Abs(Dit - S) < 0.001f) { S = Dit; I.RemoveCurrent(); } }
	Lamper.Reset(); const double Nattgrad = FMath::Clamp((Klokke(Bygd.tikk) - 1200.0) / 200.0, 0.0, 1.0);
	Folgehus(Dt); for (const Slag Hva : {Slag::Baal, Slag::Hus}) for (const int Id : Bygd.Alle(Hva))
	{
		const Ting& T = Bygd.ting.at(Id);
		if (T.slag == Slag::Baal && Slukket(T)) { if (FMath::FRand() < Dt * 2.0) Stov(FVector2D(T.x + 0.5, T.y + 0.4) * R, TEXT("poff"), 1, Farge(0xaab4cc, 0.45f), 10, -40); }
		else if (T.slag == Slag::Baal) Lamper.Add({FVector2D(T.x + 0.5, T.y + 0.6) * R, 300.0 + 12.0 * FMath::Sin(Tid * 9.0) + 8.0 * FMath::Sin(Tid * 23.0) + 90.0 * Aandlys(Id), 1.0f});
		if (const FHusliv* L = T.slag == Slag::Hus ? Husliv.Find(Id) : nullptr; L && L->Ild * Nattgrad > 0.0) Lamper.Add({Husfot(T) + FVector2D(Bygd.Huset(Id).speilvendt ? -44.0 : 44.0, 20.0), 58.0 + 3.0 * FMath::Sin(Tid * 5.3 + Id * 2.1), static_cast<float>(0.34 * Nattgrad * L->Ild)}); // bare et svakt skjær på bakken under vinduet
	}
	for (const int Id : Bygd.Alle(Slag::Fakkel)) if (const Ting& T = Bygd.ting.at(Id); T.varme > 0) Lamper.Add({FVector2D(T.x + 0.5, T.y + 0.6) * R, 172.0 + 6.0 * FMath::Sin(Tid * 9.0 + Id), 0.9f});
	for (const int Id : Bygd.Alle(Slag::Vakttaarn)) if (const Ting& T = Bygd.ting.at(Id); Nattgrad > 0.0 && Bygd.Lyser(T)) Lamper.Add({FVector2D(T.x + T.b * 0.5, T.y + T.h) * R, 172.0, static_cast<float>(0.6 * Nattgrad)});
	for (const int Id : Bygd.Alle(Slag::Legehytte)) if (Nattgrad > 0.0 && !Bygd.Pasienter(Id).empty()) { const Ting& T = Bygd.ting.at(Id); Lamper.Add({FVector2D(T.x + T.b * 0.5, T.y + T.h - 0.3) * R, 105.0, static_cast<float>(0.5 * Nattgrad)}); } // lys i vinduet når noen ligger der
	for (const int Id : Bygd.Alle(Slag::Kro)) if (const FHusliv* L = Husliv.Find(Id); L && L->Ild * Nattgrad > 0.0) { const Ting& T = Bygd.ting.at(Id); Lamper.Add({FVector2D(T.x + T.b * 0.5, T.y + T.h - 0.3) * R, 118.0 + 4.0 * FMath::Sin(Tid * 5.1 + Id), static_cast<float>(0.55 * Nattgrad * L->Ild)}); } // ildskjær fra vinduene når noen sitter der
	for (const int Id : Bygd.Alle(Slag::Smie)) if (Arbeid.Contains(Id)) { const Ting& T = Bygd.ting.at(Id); Lamper.Add({FVector2D(T.x + T.b * 0.5 + 0.5, T.y + T.h) * R, 120.0, static_cast<float>(0.25 + 0.5 * Nattgrad)}); }
	FlyttUlver(Dt);
	Brygga.Stell(Bygd, bMeny ? 0.0 : Dt * Fart); if (Nattgrad > 0.0) for (const FVector2D& L : Brygga.Lykter()) Lamper.Add({L, 150.0 + 4.0 * FMath::Sin(Tid * 5.7), static_cast<float>(0.95 * Nattgrad)});
	Bytrinnet.Stell(Bygd, Tid, [this](int32 X, int32 Y) { return (Landet(X, Y) & (FLand::VANN | FLand::VAD)) != 0; }, [this](int32 X, int32 Y) { return static_cast<int32>(Tun.Paa(X, Y)); });
	if (Nattgrad > 0.0) for (const FPlassbilde::FTing* Q : Bytrinnet.Tingene()) if (Q->Flamme > 0.0) Lamper.Add({FPlassbilde::Fot(*Q, Bytrinnet.Midt()) - FVector2D(0, 6), 96.0 + 3.0 * FMath::Sin(Tid * 8.0 + Q->X), static_cast<float>(0.55 * Nattgrad)}); // fakler, gryte og lykter
	Lagerbrann.Stell(Bygd); float Lagerild = 0.0f; if (const double Q = Lagerbrann.Ild(); Q > 0.0) { const Ting& T = Bygd.ting.at(Lagerbrann.Id()); const FVector2D Hvor = FVector2D(T.x + T.b * 0.5, T.y + T.h - 0.5) * R; Lamper.Add({Hvor, 90.0 + 300.0 * Q, 1.0f}); Lagerild = static_cast<float>(Q * FMath::Clamp(1.2 - FVector2D::Distance(Kamera, Hvor) / (16.0 * R), 0.0, 1.0)); }
	Lyd->Brann(bMeny ? 0.0f : Lagerild);
	if (Slaget) { TArray<FKrigsbilde::FLampe> Ild; Krig.Lamper(Ild); for (const FKrigsbilde::FLampe& L : Ild) Lamper.Add({L.Sted, 110.0 + 260.0 * L.Styrke, 1.0f}); }
	if (Malpop > 0.0) Malpop = FMath::Max(0.0, Malpop - Dt); int32 A = 0, B = 0; bool bNaadd = false; while (Start <= 0.0 && !Mal(A, B).IsEmpty() && A >= B && !MalVenter()) { Bygd.maalnr = Bygd.maalnr + 1 < bymaal::FORST ? Bygd.maalnr + 1 : bymaal::FORST + bymaal::Neste(Bygd, Bygd.maalnr + 1 - bymaal::FORST); bNaadd = true; } if (bNaadd) { Malpop = 1.0; Lyd->Spill(ELyd::Maal, 0.7f); }
	Lyd->Vaer(0.0f, static_cast<float>(Meny->Framside() ? 0.0 : Sandstorm(Kamera.X, Kamera.Y))); if (Meny->Framside()) Lyd->Forside(); else { for (const int Id : Bygd.Alle(Slag::Kro)) { const Ting& T = Bygd.ting.at(Id); Lyd->Kro(Id, Bygd.Kroa(Id), FVector2D(T.x + T.b * 0.5, T.y + T.h * 0.5)); } Lyd->Folg(Bygd, Kamera / R, Dt, Fart, bMeny, Tid); }
}

float ASkog::Trekrone(int32 X, int32 Y) const
{
	float S = 0.0f, V = 0.0f; for (int32 J = -2; J <= 2; ++J) for (int32 I = -2; I <= 2; ++I) { const float W = 1.0f / (1 + I * I + J * J); const int32 A = X + I, C = Y + J; V += W; if (A < 0 || C < 0 || A >= Bygd.B || C >= Bygd.H) S += W * 0.85f; else if (const Ting* T = Bygd.Paa(A, C); T && T->slag == Slag::Tre) S += W; }
	return S / V;
}

void ASkog::SeEtterEndringer()
{
	// reglene sier hva som er endret, så skjermen aldri leter gjennom hele kartet
	const bool bAlt = !Bygd.Endret(Lest, [&](const Endring& E)
	{
		const auto I = Bygd.ting.find(E.id); if (I != Bygd.ting.end() && static_cast<int32>(I->second.slag) == E.til)
		{
			const Ting& T = I->second; const FVector2D Midt((T.x + T.b * 0.5) * R, (T.y + T.h) * R);
			if (T.slag == Slag::Spire) { double Vei = 1.0; for (const Folk& F : Bygd.folk) if (FMath::Abs(F.x - T.x) < 2 && FMath::Abs(F.y - T.y) < 2) Vei = F.x > T.x ? -1.0 : 1.0; Fall.Add({FVector2D(T.x + 0.5, T.y + 0.85) * R, T.x * 131 + T.y * 17, 0.0, Vei}); }
			else if (E.fra >= 0 && (T.slag == Slag::Hus || T.slag == Slag::Lager || T.slag == Slag::Skole || T.slag == Slag::Kro || T.slag == Slag::Gruvehus || T.slag == Slag::Smie || T.slag == Slag::Vakttaarn || T.slag == Slag::Legehytte || T.slag == Slag::Brygge)) { Stov(Midt - FVector2D(0, 20), TEXT("poff"), 16, Farge(0xfff6dc, 0.8f), 110, -20); Stov(Midt - FVector2D(0, 60), TEXT("blad"), 24, Farge(Gull), 170, 170); Lyd->Spill(ELyd::Ferdig); }
			else if (E.fra < 0 && T.slag != Slag::Haug) Stov(Midt - FVector2D(0, 8), TEXT("poff"), 3, Farge(0xc9a77a, 0.6f), 40, -10);
		}
		if (E.fra == static_cast<int32>(Slag::Tre) || E.til == static_cast<int32>(Slag::Tre))
			for (int32 Y = FMath::Max(0, E.y - 2); Y <= FMath::Min(Bygd.H - 1, E.y + 2); ++Y) for (int32 X = FMath::Max(0, E.x - 2); X <= FMath::Min(Bygd.B - 1, E.x + 2); ++X) if (const int32 I2 = FVindu::Plass(X, Y); Skygger.Rute[I2] == Y * Bygd.B + X) { Skygger.Mal[I2] = Trekrone(X, Y); Lysner.Add(I2); } // resten regnes ut når de vises
	});
	if (bAlt) { Skygger.Tom(); Lysner.Reset(); }
}

FVector2D ASkog::Hjem() const { for (const int Id : Bygd.Alle(Slag::Baal)) { const Ting& T = Bygd.ting.at(Id); return FVector2D(T.x + 0.5, T.y + 0.8) * R; } return FVector2D(Kjentland.Min + Kjentland.Max) * 0.5 * R; }
// Synlig er det noen ser nå, Husket er sett før, og Ukjent har ingen sett
ASkog::ESikt ASkog::Sikt(int32 X, int32 Y) const { return !Bygd.Kjent(X, Y) ? ESikt::Ukjent : Bygd.Synlig(X, Y) || (Slagute() && Slaget->Inne(X - Slaghjorne.X, Y - Slaghjorne.Y)) ? ESikt::Synlig : ESikt::Husket; }
FVector2D ASkog::Stromen(int32 X, int32 Y) const
{
	const std::shared_ptr<const Kart>& K = Bygd.Startkart(); if (!K || !Bygd.Vokser()) return FVector2D(0, 1); // i dalen og på faste kart renner alt sørover
	if (Elvekart != K) { Elvekart = K; Elvelop = std::make_shared<const gard::Elvelop>(K); }
	const Kart::Punkt H = Bygd.Starthjorne(), Retning = Elvelop->Ved(X - H.x, Y - H.y); return FVector2D(Retning.x, Retning.y) / 1000.0;
}
int32 ASkog::Strandbredde(int32 X, int32 Y) const
{
	const std::shared_ptr<const Kart>& K = Bygd.Startkart(); if (!K || !Bygd.Vokser()) return 0; // bare i store verdener
	const Kart::Punkt H = Bygd.Starthjorne(); return gard::Strandbredde(K->fro, X - H.x, Y - H.y, static_cast<Biom>(Landet(X, Y) & FLand::BIOM));
}
uint8 ASkog::Landet(int32 X, int32 Y) const
{
	const auto Bru = [this](int32 I, int32 J) { const veinett::Slag* S = Bygd.veier.lagt.empty() ? nullptr : Bygd.Veien(I, J); return S && *S == veinett::Slag::Bru; }; // vannet fortsetter under ei bru
	// utenfor kartet fortsetter det som ligger ytterst
	const int32 A = FMath::Clamp(X, 0, Bygd.B - 1), C = FMath::Clamp(Y, 0, Bygd.H - 1); return (static_cast<uint8>(Bygd.BiomPaa(A, C)) & FLand::BIOM) | (Bygd.Vann(A, C) || Bru(A, C) ? FLand::VANN : 0) | (Bygd.Vad(A, C) && !Bru(A, C) ? FLand::VAD : 0) | (Bygd.Kjent(A, C) ? 0 : FLand::UKJENT);
}
// Er noe av landet folk har sett, midt i bildet? Da er det litt tåke å peke i rundt det, men man kan ikke dra videre ut i ingenting
bool ASkog::SerKjent(FVector2D K, double Z) const
{
	const FVector2D Halv = Vindu * 0.15 / Z; const FIntPoint A = Rute(K - Halv), C = Rute(K + Halv); if (!bUkjent) return true;
	for (int32 Y = A.Y; Y <= C.Y; ++Y) for (int32 X = A.X; X <= C.X; ++X) if (Bygd.Kjent(X, Y)) return true;
	return false;
}

// Det nærmeste stedet på vei hjem der noe kjent er midt i bildet
FVector2D ASkog::VedKjent(FVector2D K, double Z) const
{
	if (SerKjent(K, Z)) return K;
	const FVector2D Hjemme = Hjem(); K = FVector2D(FMath::Clamp(K.X, Kjentland.Min.X * R, Kjentland.Max.X * R), FMath::Clamp(K.Y, Kjentland.Min.Y * R, Kjentland.Max.Y * R)) + (K - Hjemme).GetSafeNormal() * Vindu.Size() * 0.15 / Z;
	const double Hele = FVector2D::Distance(K, Hjemme); const FVector2D Vei = (Hjemme - K).GetSafeNormal(); for (double L = 0.0; L < Hele; L += R * 2.0) if (SerKjent(K + Vei * L, Z)) // to ruter om gangen, og så nøyaktig
	{
		while (L >= R * 0.125 && SerKjent(K + Vei * (L - R * 0.125), Z)) L -= R * 0.125;
		return K + Vei * L;
	}
	return Hjemme;
}

void ASkog::FinnKjentland()
{
	// når en bygd åpnes. Det kjente landet henger sammen, så det følges i grove steg ut fra folk og bygninger, og resten av verdenen blir aldri sett på. Siden følger området med folkene
	bUkjent = Bygd.Vokser(); Kjentland = FIntRect(0, 0, Bygd.B, Bygd.H); if (!bUkjent) return;
	constexpr int32 Steg1 = 4; Kjentland = FIntRect(Bygd.B, Bygd.H, 0, 0); TSet<FIntPoint> Sett; TArray<FIntPoint> Ko;
	const auto Ta = [&](int32 X, int32 Y) { const FIntPoint Q(X / Steg1, Y / Steg1); if (X < 0 || Y < 0 || !Bygd.Kjent(Q.X * Steg1, Q.Y * Steg1) || Sett.Contains(Q)) return; Sett.Add(Q); Ko.Add(Q); Kjentland.Include(Q * Steg1); Kjentland.Include(FIntPoint(FMath::Min((Q.X + 1) * Steg1, Bygd.B), FMath::Min((Q.Y + 1) * Steg1, Bygd.H))); };
	for (const Folk& F : Bygd.folk) Ta(F.x, F.y); for (const Slag Hva : {Slag::Baal, Slag::Hus, Slag::Lager}) for (const int Id : Bygd.Alle(Hva)) Ta(Bygd.ting.at(Id).x, Bygd.ting.at(Id).y);
	while (!Ko.IsEmpty()) { const FIntPoint Q = Ko.Pop(EAllowShrinking::No) * Steg1; Ta(Q.X + Steg1, Q.Y); Ta(Q.X - Steg1, Q.Y); Ta(Q.X, Q.Y + Steg1); Ta(Q.X, Q.Y - Steg1); }
	if (Kjentland.IsEmpty()) Kjentland = FIntRect(0, 0, Bygd.B, Bygd.H);
}
void ASkog::UtvidKjentland()
{
	if (!bUkjent) return;
	for (const Folk& F : Bygd.folk) for (int32 I = 0; I < 4; ++I) for (int32 D = 4; D < 25; ++D) { const FIntPoint Q(F.x + (I == 0 ? D : I == 1 ? -D : 0), F.y + (I == 2 ? D : I == 3 ? -D : 0)); if (!Bygd.Kjent(Q.X, Q.Y)) break; Kjentland.Include(Q); Kjentland.Include(Q + FIntPoint(1, 1)); }
}

void ASkog::Stov(FVector2D Sted, const TCHAR* Figur, int32 Antall, FLinearColor Tone, double Fartt, double Tyngde)
{
	if (Fnugg.Num() > 900) return;
	for (int32 I = 0; I < Antall; ++I) { const double V = FMath::FRandRange(0.0, 2.0 * UE_DOUBLE_PI), F = Fartt * FMath::FRandRange(0.4, 1.0), L = FMath::FRandRange(0.4, 0.9); Fnugg.Add({Sted + FVector2D(FMath::FRandRange(-8.0, 8.0), FMath::FRandRange(-6.0, 6.0)), FVector2D(FMath::Cos(V) * F, FMath::Sin(V) * F - Tyngde * 0.25), L, L, FMath::FRandRange(-300.0, 300.0), Tyngde, FMath::FRandRange(0.7, 1.3), Tone, Figur}); }
}

// ------------------------------------------------ mus og taster. Flaten er 540 høy uansett vindu
int32 ASkog::FolkUnder(FVector2D Skjerm) const
{
	const FVector2D V = TilVerden(Skjerm); int32 Best = 0; double D = -1e9;
	for (const Folk& F : Bygd.folk) if (const FVis* S = Slaass(F.id) || Bygd::IKlassen(F) || Bygd::PaaKroa(F) ? nullptr : Vis.Find(F.id)) if (FMath::Abs(V.X - S->Sted.X) < 17.0 && V.Y < S->Sted.Y + 6.0 && V.Y > S->Sted.Y - 52.0 && S->Sted.Y > D) { D = S->Sted.Y; Best = F.id; }
	return Best;
}
int32 ASkog::Pekt() const { if (PanelUnder(Mus)) return 0; if (const int32 K = KortUnder(Mus)) return K; return PaaFlate(Mus) ? 0 : FolkUnder(Mus); }
FIntPoint ASkog::Maalrute(FVector2D Skjerm) const
{
	if (const int32 Hy = HytteUnder(Skjerm)) { const Ting& T = Bygd.ting.at(Hy); return FIntPoint(T.x, T.y); } // hele hytta teller, også taket
	const FVector2D V = TilVerden(Skjerm); FIntPoint Q = Rute(V); Berget.Treff(V, Q); const Ting* Her = Bygd.Paa(Q.X, Q.Y); const Jobb J = Bygd.JobbPaa(Q.X, Q.Y);
	const int32 Bolig = BoligUnder(Skjerm); // et hus dekker det som er bak det, men ikke trærne foran
	if (J != Jobb::Ingen && J != Jobb::Hogg && !Bolig) return Q; // jorder, tomter, stein og vann er flate og går foran trærne
	FIntPoint Best = Q; double Fremst = Her && Her->slag == Slag::Tre ? -1e8 : -1e9;
	for (int32 Y = Q.Y - 2; Y <= Q.Y + 6; ++Y) for (int32 X = Q.X - 3; X <= Q.X + 3; ++X) if (const Ting* Tp = Bygd.Paa(X, Y))
	{
		const Ting& T = *Tp; if (T.slag == Slag::Tre)
		{
			const int32 Fro = T.x * 131 + T.y * 17; const FVector2D F = Trefot(T), D = V - F, M = Tremaal(Planteart(T.x, T.y), Fro); const double S = 1.0 + 0.3 * Slump(Fro, 3);
			if (D.Y < 4.0 && D.Y > -112.0 * S * M.Y && FMath::Abs(D.X) < (D.Y > -36.0 * S ? 12.0 : 32.0) * S * M.X && F.Y > Fremst) { Fremst = F.Y; Best = FIntPoint(T.x, T.y); }
		}
	}
	if (Bolig) if (const Ting& T = Bygd.ting.at(Bolig); (T.y + T.h) * R > Fremst) return FIntPoint(T.x, T.y);
	return Best;
}
FIntPoint ASkog::Byggested(Slag S, FVector2D Skjerm) const
{
	int B, H; Bygd::Storrelse(S, B, H); if (S == Slag::Aaker) { B = 3; H = 2; }
	const FVector2D V = TilVerden(Skjerm) / R; const FIntPoint Ut(FMath::RoundToInt(V.X - B * 0.5), FMath::RoundToInt(V.Y - H * 0.5)); if (S != Slag::Brygge) return Ut;
	if (const FIntPoint O(Bryggeonske.x, Bryggeonske.y); Bryggeonske.fiskere && FMath::Max(FMath::Abs(O.X - Ut.X), FMath::Abs(O.Y - Ut.Y)) <= 1 && Bygd.KanBygge(S, O.X, O.Y)) return O; // det folk ønsker seg
	FIntPoint Best = Ut; int32 D = 99; for (int32 J = -2; J <= 2; ++J) for (int32 I = -2; I <= 2; ++I) if (const int32 N = I * I + J * J; N < D && Bygd.Bryggeside(Ut.X + I, Ut.Y + J)) { D = N; Best = Ut + FIntPoint(I, J); } return Best; // en brygge må ligge på ruten nøyaktig, så den finner stranda selv når musa er i nærheten
}
void ASkog::Trykk()
{
	bNede = true; Trykket = Mus; if (Dra != EDra::Bygg || !bBaerer) Dra = EDra::Ingen;
	if (Start > 0.0) { Start = FMath::Min(Start, 1.5); bNede = false; return; } // hopp over åpningen. Den som holder knappen nede til den er borte, drar ikke i kartet
	SettNabosyn(); if (Verktoy == EVerktoy::Ingen && Nabotegning.Over(Nabosyn)) { bNede = false; Byklikk(); }
	Omraadefra = Rute(TilVerden(Mus)); bMerkebort = (Verktoy == EVerktoy::Hogg || Verktoy == EVerktoy::Gruve || Verktoy == EVerktoy::Fjern) && PaaMerke(); Murruter.clear(); Murfeil.clear();
}
void ASkog::Velg(int32 Id, bool bFraKort)
{
	bFraListe = Apent == EPanel::Folk; Apent = EPanel::Ingen; Verktoy = EVerktoy::Ingen; Valgt = Id; Flere.Reset(); Paneltid = 0.0; Kortrull = 0; if (const Folk* F = Bygd.Finn(Id); F && F->jobb == Jobb::Ingen) Kortfane = KORT_JOBB; /* den som spør etter en jobb, åpnes der jobbene er */ Lyd->Spill(ELyd::Klikk); const FVector2D M = Panelmaal(); const double Nederst = 540.0 - MARG - KH - 8.0 - M.Y; FVector2D S(MARG, Nederst);
	if (bFraKort) { if (Kortrad()) for (int32 I = 0; I < static_cast<int32>(Bygd.folk.size()); ++I) if (Bygd.folk[I].id == Id) S.X = Kortsted(I).X + (KB - M.X) * 0.5; }
	else if (const FVis* V = Vis.Find(Id))
	{
		// ved siden av personen, på den siden det er plass. Under forrådet når det vises
		const FVector2D Fot = ((V->Sted - Kamera) * Zoom + Vindu * 0.5) / Flateskala(); const double Ut = 20.0 * Zoom / Flateskala() + 8.0; S = FVector2D(Fot.X + Ut, Fot.Y - 28.0 * Zoom / Flateskala() - M.Y * 0.5); if (S.X + M.X > Flatebredde() - MARG) S.X = Fot.X - Ut - M.X;
		S.Y = FMath::Max(S.Y, Vinterpanel() && S.X + M.X > Vintersted().X - 6.0 ? Vintersted().Y + VH + Rasjonh + 8.0 : LISTETOPP);
		if (Vinterpanel() && S.X + M.X > Vintersted().X - 6.0 && Nederst < Vintersted().Y + VH + Rasjonh && Fot.X - Ut - M.X >= MARG) S.X = Fot.X - Ut - M.X; // med matrasjonene er det ikke plass under
	}
	S.Y = FMath::Min(S.Y, Nederst); if (Vinterpanel() && S.Y < Vintersted().Y + VH + Rasjonh) S.X = FMath::Min(S.X, Vintersted().X - 6.0 - M.X);
	if (Smalt()) // midten av skjermen skal være fri, for det er der man ser etter det den valgte skal gjøre
	{
		const double Midt = Flatebredde() * 0.5, Kant = FMath::Max(4.0, FMath::Min(MARG, Midt - 6.0 - M.X)); const bool bHoyre1 = S.X + M.X * 0.5 > Midt && !(Vinterpanel() && S.Y < Vintersted().Y + VH + Rasjonh);
		Panelsted = FVector2D(bHoyre1 ? FMath::Clamp(S.X, FMath::Min(Midt + 6.0, Flatebredde() - Kant - M.X), Flatebredde() - Kant - M.X) : FMath::Clamp(S.X, Kant, FMath::Max(Kant, Midt - 6.0 - M.X)), S.Y); return;
	}
	Panelsted = FVector2D(FMath::Clamp(S.X, MARG, FMath::Max(MARG, Flatebredde() - MARG - M.X)), S.Y);
}
void ASkog::Kvitter(int32 Id, FVector2D Sted)
{
	FVis& V = Vis.FindOrAdd(Id); V.Sprett = 1.0; Stov(Sted, TEXT("prikk"), 10, Farge(Gull), 90, 100); if (const Folk* F = Bygd.Finn(Id)) Oppsprett.Add({V.Sted - FVector2D(0, 58), FString(Yrke(F->jobb) ? Yrke(F->jobb)->Navn : TEXT("Free time")) + TEXT("!"), -1, 0.0});
	Lyd->Spill(ELyd::Kort); if (const Folk* F = Bygd.Finn(Id)) Lyd->Svar(*F, true); Valgt = 0; if (bFraListe && !Kortrad()) Apent = EPanel::Folk; bFraListe = false;
}
void ASkog::Slipp()
{
	if (!bNede) return;
	bNede = false; const EDra D = Dra == EDra::Bygg && bBaerer && PaaFlate(Mus) ? EDra::Ingen : Dra; Dra = EDra::Ingen; if (const int32 K = D == EDra::Ingen ? MeldingUnder(Trykket) : 0) { if (MeldingUnder(Mus) == K) Meldingsklikk(K); return; } if (KlikkKart()) return; // et klikk på en knapp legger fra seg bygningen
	if (D == EDra::Ingen)
	{
		if (Apent == EPanel::Byen && !bMeny) { if (const int32 K = ByfeltUnder(Mus); K >= 0 && K == ByfeltUnder(Trykket)) Byvalg(K); return; } // siden dekker alt
		if (Stortre()) { if (const int32 K = TallUnder(Mus); K >= 0 && K == TallUnder(Trykket)) Tallknapp(K); return; } // knappene som ligger under, er skjult
		// trykket ned ett sted og sluppet et annet er ikke et klikk
		if (KnappUnder(Trykket) != KnappUnder(Mus) || JobbUnder(Trykket) != JobbUnder(Mus) || BarneknappUnder(Trykket) != BarneknappUnder(Mus) || KortknappUnder(Trykket) != KortknappUnder(Mus) || PanelUnder(Trykket) != PanelUnder(Mus) || KortUnder(Trykket) != KortUnder(Mus) || FolkeknappUnder(Trykket) != FolkeknappUnder(Mus) || ListeUnder(Trykket) != ListeUnder(Mus) || ByggUnder(Trykket) != ByggUnder(Mus) || VerktoyUnder(Trykket) != VerktoyUnder(Mus) || TallUnder(Trykket) != TallUnder(Mus)) return;
		if (JobbUnder(Mus) < 0 && !PanelUnder(Mus)) if (const int32 K = KnappUnder(Mus); K >= 0) { Knapp(K); return; }
		if (bMeny) return;
		if (const int32 J = JobbUnder(Mus); J >= 0) { if (!Folkets(selvstyre::Omraade::Jobber)) GiAlle([&](int32 Id) { return Bygd.GiJobb(Id, Jobbvalg(J)); }); return; }
		if (const int32 K = BarneknappUnder(Mus); K >= 0) { Barneknapp(K); return; }
		if (FolgUnder(Mus)) { if (FolgUnder(Trykket)) Folg(Valgt); return; }
		if (const int32 K = KortknappUnder(Mus); K >= 0) { Kortklikk(K); return; }
		if (PanelUnder(Mus) && Kortkryss().Har(TilFlate(Mus))) { if (Kortkryss().Har(TilFlate(Trykket))) { Valgt = 0; Flere.Reset(); Lyd->Spill(ELyd::Slipp); } return; }
		if (PanelUnder(Mus)) { if (const int32 Hvem = Valgt; !Mange() && (Tallsnarvei().Har(TilFlate(Mus)) || Slektsnarvei().Har(TilFlate(Mus)))) { bPersontall = Tallsnarvei().Har(TilFlate(Mus)); Apne(EPanel::Tall); Tallfane = Tallside = 0; Tallknapp(PERSONEN + Hvem); } return; }
		if (const int32 K = HusUnder(Mus); K >= 0) { if (HusUnder(Trykket) == K) Husklikk(K); return; }
		if (const int32 K = RasjonUnder(Mus); K >= 0) { if (RasjonUnder(Trykket) == K) Velgrasjon(K); return; }
		if (KryssUnder(Mus)) { if (KryssUnder(Trykket)) Lukkryss(); return; }
		if (MalUnder(Mus)) { if (MalUnder(Trykket)) Vismal(); return; }
		if (DagUnder(Mus)) { if (DagUnder(Trykket)) Apne(Apent == EPanel::Forraad ? EPanel::Ingen : EPanel::Forraad); return; }
		if (const int32 K = NyttUnder(Mus); K >= 0) { if (NyttUnder(Trykket) == K) Nyttklikk(K); return; }
		if (const int32 K = AandUnder(Mus); K >= 0) { if (AandUnder(Trykket) == K) Aandklikk(K); return; }
		if (const int32 K = SakUnder(Mus); K >= 0) { if (SakUnder(Trykket) == K) Sakklikk(K); return; }
		if (VarerUnder(Mus)) { if (VarerUnder(Trykket)) Apne(Apent == EPanel::Varer ? EPanel::Ingen : EPanel::Varer); return; }
		if (const int32 K = ByggUnder(Mus); K >= 0) { Byggvalg(K); return; }
		if (const int32 K = VerktoyUnder(Mus); K >= 0) { TaVerktoy(static_cast<EVerktoy>(K + 1)); return; }
		if (const int32 K = FolkeknappUnder(Mus); K >= 0) { Folkeknapp(K); return; }
		if (const int32 K = TallUnder(Mus); K >= 0) { Tallknapp(K); return; }
		if (const int32 F = KortUnder(Mus); F && Skift()) { Veksle(F, true); return; }
		if (const int32 F = KortUnder(Mus)) { const bool bListe = !Kortrad(), bSamme = F == Valgt; if (!bSamme) Velg(F, true); if (const FVis* V = Vis.Find(F); V && (bListe || bSamme)) { Kameramal = V->Sted - FVector2D(0, 20); Lyd->Spill(ELyd::Klikk); } return; } // klikk en gang til for å se personen
		if (Plassen() && Plassknapp().Har(TilFlate(Mus))) { if (Plassknapp().Har(TilFlate(Trykket)) && !Folkets(selvstyre::Omraade::Bygging) && Bygd.Fjern(Plassvalgt)) { Apent = EPanel::Ingen; Lyd->Spill(ELyd::Slipp); } return; }
		if (HyttepanelUnder(Mus)) { Hytteklikk(); return; }
		if (SkolepanelUnder(Mus)) { Skoleklikk(); return; }
		if (KropanelUnder(Mus)) { Kroklikk(); return; }
		if (AakerpanelUnder(Mus)) { Aakerklikk(); return; }
		if (PaaFlate(Mus)) return;
		if (Verktoy > EVerktoy::Velg) { if (!PaaFlate(Trykket)) BrukVerktoy(); return; }
		if (const husbygg::Del Q = HusfeltUnder(Mus); Q != husbygg::Del::Ingen) { if (HusfeltUnder(Trykket) == Q) { Husdel = Q; Lyd->Spill(ELyd::Klikk); } return; }
		if (const int32 F = FolkUnder(Mus); F && Skift()) { Veksle(F, false); return; }
		if (const int32 F = FolkUnder(Mus)) { if (F != Valgt) Velg(F, false); else { Valgt = 0; Lyd->Spill(ELyd::Slipp); } return; }
		if (!Valgt && (Apneplass(Mus) || Apnehus(Mus) || Gravklikk())) return;
		if (Apent != EPanel::Ingen) { Apne(EPanel::Ingen); return; } // et klikk utenfor lukker bare panelet
		if (Nabotegning.Apent()) { Nabotegning.Lukk(); Lyd->Spill(ELyd::Slipp); return; }
		if (!Valgt && !HytteUnder(Mus) && KlikkBy(Rute(TilVerden(Mus)))) return;
		if (!Valgt && !HytteUnder(Mus)) if (const int32 J = AakerUnder(Mus)) { VelgHytte(J == Hytte ? 0 : J); return; }
		if (!Valgt) { if (const int32 H = HytteUnder(Mus); H != Hytte) VelgHytte(H); else if (H) VelgHytte(0); return; }
		// snarveien: rett på et tre, en stein, et jorde, vannet, en tomt eller et lager
		const FIntPoint Q = Maalrute(Mus); bool bFikk = false;
		if (Bygd.JobbPaa(Q.X, Q.Y) != Jobb::Ingen && Folkets(selvstyre::Omraade::Jobber)) { Valgt = 0; return; }
		if (Bygd.JobbPaa(Q.X, Q.Y) != Jobb::Ingen) GiAlle([&](int32 Id) { const bool bGitt = Bygd.GiOppgave(Id, Q.X, Q.Y); bFikk |= bGitt; return bGitt; }); else if (!HytteUnder(Mus)) { Valgt = 0; Lyd->Spill(ELyd::Slipp); }
		if (const int32 H = HytteUnder(Mus); H && !bFikk) VelgHytte(H); // full av folk, og panelet viser hvem
		return;
	}
	if (D == EDra::Omraade) { Dra = D; BrukVerktoy(); Dra = EDra::Ingen; return; } if (D == EDra::Kart || D == EDra::Tre) return; if (D == EDra::Velg) { VelgFirkant(); return; }
	const bool bFlate = TilFlate(Mus).Y > 450.0 && (KortUnder(Mus) || FolkeknappUnder(Mus) >= 0 || ByggUnder(Mus) >= 0 || VerktoyUnder(Mus) >= 0);
	if (D == EDra::Bygg && !bFlate)
	{
		const FIntPoint Q = Byggested(DraSlag, Mus); bool bGikk = false;
		if (DraSlag == Slag::Aaker) { for (int32 I = 0; I < 6; ++I) bGikk |= Bygd.Bygg(DraSlag, Q.X + I % 3, Q.Y + I / 3) >= 0; } else bGikk = Bygd.Bygg(DraSlag, Q.X, Q.Y) >= 0;
		Lyd->Spill(bGikk ? ELyd::Kort : ELyd::Feil); if (bGikk && Utvikler) Utvikler->Bygde(DraSlag);
		// var det ikke plass, kan man prøve et annet sted. Holder man Shift, får man en ny av samme slag
		if (Skift() || (!bGikk && bBaerer)) { Dra = EDra::Bygg; bBaerer = true; }
	}
}

bool ASkog::InputKey(const FInputKeyEventArgs& A)
{
	if (Meny && Meny->Tast(A)) return true;
	if (Utvikler && Utvikler->Tast(A)) return true;
	const bool bNed = A.Event == IE_Pressed || A.Event == IE_DoubleClick;
	if (bNed && A.Key != EKeys::SpaceBar) Filmstopp(); // pause stopper tiden, ikke filmen
	if (bNed && Start <= 0.0 && !bMeny && !Bygd.utland.byer.empty()) { if (A.Key == EKeys::T) { Byknapp(); return true; } SettNabosyn(); if (!bKart && Nabotegning.Tast(Nabosyn, A.Key)) return true; }
	if (A.Key == EKeys::LeftMouseButton && (bNed || A.Event == IE_Released))
	{
		if (UGameViewportClient* V = GetWorld()->GetGameViewport(); V && !bTest) { FVector2D M; if (V->GetMousePosition(M)) Mus = M; }
		if (bNed) Trykk(); else Slipp(); return true;
	}
	if (bNed && A.Key == EKeys::RightMouseButton)
	{
		if (bKart) Aapnekart(false);
		else if (Dra != EDra::Ingen) { Dra = EDra::Ingen; bNede = false; } // angre
		else if (Verktoy != EVerktoy::Ingen && !bMeny) TaVerktoy(EVerktoy::Ingen);
		else if (Valgt && !bMeny) { Valgt = 0; Lyd->Spill(ELyd::Slipp); }
		else if (Apent != EPanel::Ingen && !bMeny) Apne(EPanel::Ingen);
		else if (Hytte && !bMeny) VelgHytte(0);
		else if (!bMeny && !PaaFlate(Mus)) { if (Fjern(Mus)) Lyd->Spill(ELyd::Slipp); }
		return true;
	}
	if (bNed && Start <= 0.0 && !bMeny && A.Key == EKeys::M) { Aapnekart(!bKart); return true; }
	if (bNed && Start <= 0.0 && !bMeny && (A.Key == EKeys::H || A.Key == EKeys::Home)) { Aapnekart(false); Valgt = Folges = 0; Kameramal = Hjem(); Lyd->Spill(ELyd::Klikk); return true; }
	if (bNed && Start <= 0.0 && !bMeny && !bKart && A.Key == EKeys::F && (Folges || (Valgt && Flere.Num() < 2) || (Filmen() && !Bygd.film.Tom()))) { if (Valgt) Folg(Valgt); else if (!Folges) Filmfamilie(0); else { Folges = 0; Lyd->Spill(ELyd::Slipp); } return true; }
	if (const FKey T[] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight}; bNed && Start <= 0.0 && !bMeny && !bKart) for (int32 I = 0; I < static_cast<int32>(std::size(T)); ++I) if (A.Key == T[I]) { bNede = false; TaVerktoy(static_cast<EVerktoy>(I + 1)); return true; }
	if (bNed && A.Key == EKeys::Escape) { if (bKart) Aapnekart(false); else if (Dra != EDra::Ingen) { Dra = EDra::Ingen; bNede = false; } else if (Verktoy != EVerktoy::Ingen && !bMeny) TaVerktoy(EVerktoy::Ingen); else if (Start > 0.0) Start = FMath::Min(Start, 1.5); else if (Valgt && !bMeny) Valgt = 0; else if (Apent != EPanel::Ingen && !bMeny) Apne(EPanel::Ingen); else if (Hytte && !bMeny) VelgHytte(0); else if (Folges && !bMeny) Folges = 0; else Meny->Apne(FMeny::ESide::Pause); return true; }
	if (bNed && A.Key == EKeys::SpaceBar) { if (Start > 0.0) Start = FMath::Min(Start, 1.5); else Knapp(Fart == 0 ? 1 : 0); return true; }
	if (bNed && Start <= 0.0 && !bMeny && !bKart && Dra == EDra::Ingen && (A.Key == EKeys::B || (A.Key == EKeys::J && !Kortrad()))) { if (A.Key == EKeys::B) Byggvalg(BYGGKNAPP); else Folkeknapp(FOLK); return true; } // i en liten bygd står alle nederst, og det er ingen liste
	if (bNed && A.Key == EKeys::P && !bMeny && Start <= 0.0) { Knapp(5); return true; }
	if (bNed && A.Key == EKeys::G && !bMeny && !bKart && Start <= 0.0 && !Bygd.utland.byer.empty()) { Knapp(9); return true; }
	if (bNed && A.Key == EKeys::O && !bMeny && !bKart && Start <= 0.0) { Knapp(4); return true; }
	if (bNed && A.Key == EKeys::N && !bMeny && !bKart && Start <= 0.0) { Knapp(8); return true; }
	if (Start > 0.0 && (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown)) return true; // åpningen styrer zoomen selv
	if (bNed && (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown) && !bMeny && bKart) { Karthjul(A.Key == EKeys::MouseScrollUp ? 1 : -1); return true; }
	if ((A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown) && !bMeny && !bKart && Apent == EPanel::Byen) { if (bNed) Kronikehjul(A.Key == EKeys::MouseScrollUp ? -1 : 1); return true; } // kartet bak skal ikke zoome
	if (bNed && (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown) && !bMeny && Tallhjul(A.Key == EKeys::MouseScrollUp ? -1 : 1)) return true;
	if (bNed && (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown) && !bMeny && Hyttehjul(A.Key == EKeys::MouseScrollUp ? -1 : 1)) return true;
	if (bNed && (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown) && !bMeny && Kortrulling(A.Key == EKeys::MouseScrollUp ? -1 : 1)) return true;
	if (bNed && (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown) && !bMeny && ListeUnder(Mus)) { Rull = FMath::Clamp(Rull + (A.Key == EKeys::MouseScrollUp ? -29.0 : 29.0), 0.0, Folkeliste().Maks); return true; }
	if (bNed && (A.Key == EKeys::MouseScrollUp || A.Key == EKeys::MouseScrollDown)) { const double T[] = {1.0, 1.35, UTSIKT, 2.5, 4.0}; int32 I = 2; for (int32 K = 0; K < 5; ++K) if (FMath::Abs(T[K] - Zoommal) < 0.01) I = K; Zoomtil(T[FMath::Clamp(I + (A.Key == EKeys::MouseScrollUp ? 1 : -1), 0, 4)]); return true; }
	return Super::InputKey(A);
}

void ASkog::Tegnet(TCHAR C) { if (Utvikler && Utvikler->Tegnet(C)) return; if (Meny) Meny->Tegnet(C); }
bool USkogvindu::InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Tegn)
{
	if (UWorld* W = GetWorld()) if (ASkog* S = Cast<ASkog>(W->GetFirstPlayerController())) S->Tegnet(Tegn);
	return Super::InputChar(InViewport, ControllerId, Tegn);
}

bool ASkog::Barn(int32 Id) const { for (const Folk& F : Bygd.folk) if (F.id == Id) return F.barn && !Bygd::Ung(F); return false; }
bool ASkog::MalVenter() const { return Bygd.maalnr == 7 && Bygd.Aar() == 1 && Bygd.Tid() < Aarstid::Host; }
FString ASkog::Navn(int32 Id) const { for (const Folk& F : Bygd.folk) if (F.id == Id) return UTF8_TO_TCHAR(F.navn.c_str()); return FString(); }
void ASkog::Feire(int32 X, int32 Y, FLinearColor Tone) { const FVector2D S = FVector2D(X + 0.5, Y + 0.3) * R; Stov(S - FVector2D(0, 20), TEXT("prikk"), 36, Tone, 120, 90); Stov(S - FVector2D(0, 20), TEXT("blad"), 14, Tone, 90, 60); Lyd->Spill(ELyd::Maal, 0.6f); }
