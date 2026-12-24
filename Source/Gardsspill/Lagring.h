// Lagringene til spilleren på disken. Hva som står i en fil og hvordan den skrives trygt, ligger i Kjerne/Arkiv.h.
// Hvert spill («linje») har én automatisk lagring, auto-<linje>, og så mange egne som spilleren vil, save-<tid>. Bildene ligger ved siden av som .png.
// Gamle lagringer (skogen.txt og skogen_forrige*.txt) kopieres hit første gang. Originalene røres aldri.
#pragma once

#include "CoreMinimal.h"

#include "Kjerne/Arkiv.h"
#include "Kjerne/Bygd.h"

inline FString Ord8(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
inline std::string Ord8(const FString& S) { return std::string(TCHAR_TO_UTF8(*S)); }

struct FLagret
{
	std::string Fil; gard::arkiv::Hode Hode; gard::arkiv::Svar Svar;
	bool Kan() const { return Svar == gard::arkiv::Svar::Hel || Svar == gard::arkiv::Svar::Reserve; } // kan åpnes
};

class FLagring
{
public:
	explicit FLagring(const FString& InMappe);
	TArray<FLagret> Alle();                       // den nyeste først
	int32 HentGamle(const FString& Fra);          // hvor mange som kom med. De som ikke kunne leses, nevnes i Varsel
	void NyttSpill(const FString& By);            // de neste lagringene gjelder et nytt spill
	gard::arkiv::Svar Hent(const std::string& Fil, gard::Bygd& Ut); // Ut er urørt når det ikke går
	bool Selv(const gard::Bygd& B);               // den automatiske lagringen. Gjør ingenting når bygda alt er lagret slik den er
	bool Lagre(const std::string& Fil, const FString& Navn, const gard::Bygd& B); // Fil er tom for en ny. Fillagret er den som ble skrevet
	bool Slett(const std::string& Fil);
	std::string Autofil() const { return "auto-" + Naa.linje; }
	std::string Lesauto();                        // bygda i den automatiske lagringen, slik den ligger på disken
	FString Bildefil(const std::string& Fil) const { return Mappe / Ord8(Fil) + TEXT(".png"); }
	static FString Naar(int64 Tid);               // «Today, 20:14»

	gard::arkiv::Hode Naa;                        // navnet på bygda og hvilket spill det er
	std::string Sist, Fillagret;                  // Sist: bygda slik den sist ble lagret eller åpnet
	FString Varsel, Mappe;
	TFunction<std::string()> Tall; std::string Sisttall; // statistikken ligger i sin egen del, «tall». Tall gir den som skal lagres, og Sisttall er den som fulgte med bygda som sist ble åpnet

private:
	bool Skriv(const std::string& Fil, const FString& Navn, bool bSelv, const gard::Bygd& B, const std::string& S);
	static std::string Nummer();
	TSharedPtr<gard::arkiv::Disk> D;
};
