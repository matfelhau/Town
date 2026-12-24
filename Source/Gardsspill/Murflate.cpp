// Muren og porten i bygda på kartet. Reglene er i Kjerne/Mur.cpp og bildene i Murbilde.cpp. Her regnes det ut hvilke naboer som står, hvor hel muren er, og om porten er åpen
#include "Spill.h"
#include "Murbilde.h"
#include "Tegnehjelp.h"
#include "Kjerne/Juks.h"

using namespace gard;

// En ferdig mur, en byggeplass eller det som ligger igjen etter et angrep. Del 1 er den sørlige ruten i en port som går oppover, så den som går gjennom, kommer mellom stolpene
void ASkog::TegnMur(const Ting& T, int32 Del, const FStil& Stil)
{
	const bool bV = Sno > 0.15 + 0.7 * tegning::Slump(T.x * 131 + T.y * 17, 9), bTomt = T.slag == Slag::Tomt, bPort = (bTomt ? T.blir : T.slag) == Slag::Port, bOpp = T.h > 1;
	const auto Staar = [this](int32 X, int32 Y) { const Ting* N = Bygd.Paa(X, Y); return N && Bygd::ErMur(N->slag) && Bygd.Murliv(N->id, N->x == X && N->y == Y ? 0 : 1) > 0; };
	FStil S = Stil; if (Bygd.Rives(T.id)) S.Tone = S.Tone * FLinearColor(1.0f, 0.62f, 0.55f, 1.0f); // merket for å rives
	if (bTomt)
	{
		const double Ferdig = 1.0 - static_cast<double>(T.arbeid) / Bygd::Arbeid(T.blir);
		for (int32 I = 0; I < T.b * T.h; ++I) if (const int32 X = T.x + (bOpp ? 0 : I), Y = T.y + (bOpp ? I : 0); T.mengde && Ferdig <= 0.0) FMurbilde::Mur(*P, X, Y, bOpp ? 5 : FMurbilde::Maske(X, Y, Staar), 0.0, bV, S); else FMurbilde::Bygges(*P, X, Y, bPort ? 0 : FMurbilde::Maske(X, Y, Staar), FMath::Min(Ferdig, 0.99), bV, S);
		return;
	}
	const auto Skade = [&] { if (const Ting* N = Bygd.Paa(T.x, T.y - 1); N && N->slag == Slag::Mur) FMurbilde::Skade(*P, N->x, N->y, FMurbilde::Maske(N->x, N->y, Staar), static_cast<double>(Bygd.Murliv(N->id)) / tall::MUR_HEL, Stil); }; // hoggene i ruten nord for denne ville ellers blitt dekket
	if (!bPort) { FMurbilde::Mur(*P, T.x, T.y, FMurbilde::Maske(T.x, T.y, Staar), static_cast<double>(Bygd.Murliv(T.id)) / tall::MUR_HEL, bV, S); Skade(); return; }
	// om dagen står porten åpen. Om natten lukkes den, og åpnes for den som kommer. I et angrep er det reglene som sier om noen rakk å lukke den
	FMurbilde::EPort Stand = FMurbilde::EPort::Aapen; const FVector2D M((T.x + T.b * 0.5) * R, (T.y + T.h * 0.5) * R);
	if (Bygd.Murliv(T.id, 0) <= 0 || Bygd.Murliv(T.id, 1) <= 0) Stand = FMurbilde::EPort::Brutt; else if (Slaget) { if (Bygd.PortStengt(T)) Stand = FMurbilde::EPort::Lukket; }
	else if (Bygd.Natt()) { Stand = FMurbilde::EPort::Lukket; for (const auto& [Id, V] : Vis) if (FVector2D::Distance(V.Sted, M) < 1.6 * R) Stand = FMurbilde::EPort::Aapen; }
	if (bOpp) FMurbilde::Port(*P, T.x, T.y, true, Del, Stand, bV, S); else FMurbilde::Port(*P, T.x, T.y, false, 1, Stand, bV, S);
}

// Selvtesten -Mur: en palisade rundt bygda med to porter, først som tomter, så ferdig om dagen, om natten, i et angrep og om vinteren
void ASkog::LagMurtest()
{
	const auto Gjor = [this](TFunction<void()> F) { Steg.Add([F] { F(); return true; }); }; const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); }; const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	const auto Frem = [this](int32 Hoyst, TFunction<bool()> Ferdig) { for (int32 I = 0; I < Hoyst && !Ferdig(); ++I) { Bygd.Tikk(); Tall.Folg(Bygd, Bygd.teller); } return Ferdig(); };
	const auto Regnskap = [this] { bool bRett = true; for (int32 V = 0; V < VARER; ++V) bRett &= Juks::Avvik(Bygd, static_cast<Vare>(V)) == 0; return bRett; };
	const auto Se = [this](double X, double Y, double Z) { Kameramal = Hjem() + FVector2D(X, Y) * R; Zoommal = Z; };
	constexpr int32 BREDT = 9, HOYT = 7;

	Gjor([=, this]
	{
		Start = 0.0; Fart = 1; const FIntPoint B = Rute(Hjem()); for (int32 Y = -HOYT - 1; Y <= HOYT + 2; ++Y) for (int32 X = -BREDT - 1; X <= BREDT + 1; ++X) if (FMath::Abs(X) >= BREDT - 1 || FMath::Abs(Y) >= HOYT - 1) Juks::Rydd(Bygd, B.X + X, B.Y + Y);
		for (int32 I = 0; I < 8; ++I) Juks::NyVoksen(Bygd, I % 2 != 0, false, 0, 0); for (const FIntPoint Q : {FIntPoint(-7, -5), FIntPoint(3, -5), FIntPoint(-7, 2)}) Juks::Sett(Bygd, Slag::Hus, B.X + Q.X, B.Y + Q.Y); for (const Vare V : {VED, KAAL, FISK, STEIN}) Juks::Gi(Bygd, V, 60);
		std::vector<std::pair<int, int>> Ring; for (int32 X = -BREDT; X <= BREDT; ++X) for (const int32 Y : {-HOYT, HOYT}) Ring.push_back({B.X + X, B.Y + Y}); for (int32 Y = -HOYT + 1; Y < HOYT; ++Y) for (const int32 X : {-BREDT, BREDT}) Ring.push_back({B.X + X, B.Y + Y});
		Sjekk(TEXT("portene kan settes ned"), Bygd.ByggPort(B.X, B.Y + HOYT, false) >= 0 && Bygd.ByggPort(B.X + BREDT, B.Y - 1, true) >= 0); const int32 N = Bygd.ByggMur(Ring); Sjekk(TEXT("resten av ringen kan settes ned"), N > 40);
		Sjekk(TEXT("noen begynner på muren"), Frem(2 * DOGN, [this] { return Bygd.Alle(Slag::Mur).size() >= 6; })); Sjekk(TEXT("varene stemmer mens de bygger"), Regnskap()); Se(0, 0, UTSIKT);
	});
	Vent(1.2); Ta(TEXT("95_muren_bygges"));
	Gjor([=, this] { Juks::Ferdigstill(Bygd); Juks::Til(Bygd, Juks::Klokke::Middag); Sjekk(TEXT("to porter og en hel mur står"), Bygd.Alle(Slag::Port).size() == 2 && Bygd.Alle(Slag::Tomt).empty()); const FIntPoint B = Rute(Hjem()); Sjekk(TEXT("folk kommer ut gjennom porten"), Juks::Henger(Bygd, B.X, B.Y + 2, B.X, B.Y + HOYT + 2)); if (!Bygd.folk.empty()) Juks::Flytt(Bygd, Bygd.folk[0].id, B.X, B.Y + HOYT); });
	Vent(1.2); Ta(TEXT("95b_muren_staar")); Gjor([=] { Se(1, HOYT - 1, 3.0); }); Vent(1.2); Ta(TEXT("95c_porten_naer")); Gjor([=] { Se(BREDT - 1, 0, 3.0); }); Vent(1.2); Ta(TEXT("95d_porten_i_siden"));
	Gjor([=, this] { Juks::Til(Bygd, Juks::Klokke::Natt); Se(0, HOYT - 2, 2.0); }); Vent(1.5); Ta(TEXT("95e_om_natten"));
	Gjor([=, this] { Juks::Til(Bygd, Juks::Klokke::Middag); Sjekk(TEXT("noen vil angripe"), Juks::Angrep(Bygd, 8, true) >= 0); Sjekk(TEXT("de kommer"), Frem(3 * DOGN, [this] { return Bygd.strid.flokk > 0; })); });
	Gjor([=, this]
	{
		const auto Skadd = [this] { for (const Slag S : {Slag::Mur, Slag::Port}) for (const int Id : Bygd.Alle(S)) for (int32 D = 0; D < (S == Slag::Port ? 2 : 1); ++D) if (Bygd.Murliv(Id, D) < tall::MUR_HEL * 9 / 10) return Id; return -1; };
		int32 Hit = -1; Frem(DOGN, [&] { Hit = Skadd(); return Hit >= 0 || Bygd.strid.flokk == 0; }); Sjekk(TEXT("de må hogge seg gjennom"), Hit >= 0); if (Hit >= 0) { const Ting& T = Bygd.ting.at(Hit); Kameramal = FVector2D((T.x + 0.5) * R, (T.y + 0.5) * R); Zoommal = 2.6; }
	});
	// figurene må rekke fram til muren på skjermen også, og hoggene skal synes
	Vent(2.5); Steg.Add([this] { for (const int Id : Bygd.Alle(Slag::Mur)) if (Bygd.Murliv(Id) < tall::MUR_HEL / 3) return true; return Stegtid > 12.0; }); Ta(TEXT("95f_de_hogger")); Gjor([=, this] { Sjekk(TEXT("det tar slutt samme dag"), Frem(DOGN, [this] { return Bygd.strid.flokk == 0; })); Sjekk(TEXT("varene stemmer etterpå"), Regnskap()); }); Vent(1.0); Ta(TEXT("95g_etterpaa"));
	Gjor([=, this] { Juks::Til(Bygd, Aarstid::Vinter); Juks::Til(Bygd, Juks::Klokke::Middag); Se(0, 1, UTSIKT); }); Vent(2.5); Ta(TEXT("95h_om_vinteren"));
}
