// Lagringene til spilleren på disken. Hva som står i en fil og hvordan den skrives trygt, ligger i Kjerne/Arkiv.h.
// Hvert spill («linje») har én automatisk lagring, auto-<linje>, og så mange egne som spilleren vil, save-<tid>. Bildene ligger ved siden av som .png.
// back-<linje>-1 til 3 er eldre kopier av den automatiske, med noen dager mellom, se arkiv::Kopier.
// Gamle lagringer (skogen.txt og skogen_forrige*.txt) kopieres hit første gang. Originalene røres aldri.
#pragma once

#include "CoreMinimal.h"
#include "Async/Async.h"

#include <set>

#include "Kjerne/Arkiv.h"
#include "Kjerne/Bygd.h"

inline FString Ord8(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
inline std::string Ord8(const FString& S) { return std::string(TCHAR_TO_UTF8(*S)); }

struct FLagret
{
	std::string Fil; gard::arkiv::Hode Hode; gard::arkiv::Svar Svar; FDateTime Skrevet; // Skrevet er tiden på filen
	bool Kan() const { return Svar == gard::arkiv::Svar::Hel || Svar == gard::arkiv::Svar::Reserve; } // kan åpnes
};

class FLagring
{
public:
	explicit FLagring(const FString& InMappe); ~FLagring() { Vent(); }
	TArray<FLagret> Alle();                       // den nyeste først
	int32 HentGamle(const FString& Fra);          // hvor mange som kom med. De som ikke kunne leses, nevnes i Varsel
	void NyttSpill(const FString& By);            // de neste lagringene gjelder et nytt spill
	gard::arkiv::Svar Hent(const std::string& Fil, gard::Bygd& Ut); // Ut er urørt når det ikke går
	bool Selv(const gard::Bygd& B);               // den automatiske lagringen. Gjør ingenting når bygda alt er lagret slik den er
	void Selvbak(const gard::Bygd& B);            // det samme uten at spillet venter på disken. Gikk det galt, sier Feilet fra én gang
	bool Feilet();
	void Vent();                                  // til den er ferdig. Alt annet her som rører disken, gjør det først
	bool Lagre(const std::string& Fil, const FString& Navn, const gard::Bygd& B); // Fil er tom for en ny. Fillagret er den som ble skrevet
	bool Slett(const std::string& Fil);
	std::string Autofil() const { return "auto-" + Naa.linje; }
	std::string Lesauto();                        // bygda i den automatiske lagringen, slik den ligger på disken
	FString Bildefil(const std::string& Fil) const { return Mappe / Ord8(Fil) + TEXT(".png"); }
	static FString Naar(int64 Tid);               // «Today, 20:14»

	gard::arkiv::Hode Naa;                        // navnet på bygda og hvilket spill det er
	std::string Sist, Fillagret;                  // Sist: bygda slik den sist ble lagret eller åpnet
	FString Varsel, Mappe, Feil;                  // Feil: hvorfor den siste lagringen ikke gikk, til spilleren
	TFunction<std::string()> Tall; std::string Sisttall; // statistikken ligger i sin egen del, «tall». Tall gir den som skal lagres, og Sisttall er den som fulgte med bygda som sist ble åpnet

private:
	enum class EUtfall { Lagret, Disk, Bygd /* den kunne ikke åpnes igjen, så den fikk ikke ta plassen til en som kan */ };
	struct FJobb { std::string Fil; gard::arkiv::Fil Hva; EUtfall Utfall = EUtfall::Lagret; TUniquePtr<gard::Bygd> Bygd1; /* bygda som skal skrives, når delen «bygd» ikke er laget ennå */ };
	TSharedPtr<FJobb> Jobb(const std::string& Fil, const FString& Navn, bool bSelv, const gard::Bygd& B) const;
	static void Utfor(gard::arkiv::Disk& D, FJobb& J); // kan gå på en annen tråd
	bool Avslutt(const FJobb& J);
	static std::string Nummer();
	TSharedPtr<gard::arkiv::Disk> D; TSharedPtr<FJobb> Bak; TFuture<void> Arbeid; bool bFeilet = false; std::set<std::string> Darlige; // hele filer med en bygd som likevel ikke kunne åpnes
};
