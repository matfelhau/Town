// Det som nettopp skjedde i reglene, blir til lyder, gnister og korte beskjeder. Hvordan beskjedene vises, står i Meldingsflate.cpp
#include "Tegnehjelp.h"
#include "Kjerne/Klipperkobling.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr uint32 GOD = 0x8ff0b4, ILLE = 0xff8a7c, GUL = 0xffd9a0, KALD = 0xcfe6ff; // de vonde går foran i køen

// En ny hendelse får én linje her. En står etter ett navn og Flere etter flere navn, og de slås sammen når det samme skjer med mange.
// Er Flere tom, gjelder det hele bygda, og En er hele setningen. Er En tom også, er det bare en lyd. Trenger den noe mer, får den sin egen gren i LesHendelser
struct FVanlig { int32 Slag; ELyd Lyd; float Styrke; const TCHAR *En, *Flere, *Ikon; uint32 Tone; };
const FVanlig* Vanlig(int32 Slag)
{
	static const FVanlig Alle[] = {
		{Hendelse::Par, ELyd::Frieri, 0.8f, TEXT(" fell in love"), TEXT(" fell in love"), nullptr, GOD},
		{Hendelse::Fodt, ELyd::Spedbarn, 0.7f, TEXT(" was born"), TEXT(" were born"), nullptr, GOD},
		{Hendelse::Voksen, ELyd::Klikk, 0.0f, TEXT(" is all grown up"), TEXT(" are all grown up"), nullptr, GOD},
		{Hendelse::Kom, ELyd::Reisende, 0.7f, TEXT(" moved in"), TEXT(" moved in"), nullptr, GOD},
		{Hendelse::Dro, ELyd::Klikk, 0.0f, TEXT(" gave up and left"), TEXT(" gave up and left"), nullptr, ILLE},
		{Hendelse::Vinter, ELyd::Klikk, 0.0f, TEXT("Winter is here. Nothing grows now"), nullptr, TEXT("t_vinter"), KALD},
		{Hendelse::Vaar, ELyd::Klikk, 0.0f, TEXT("Spring! Time to plant again"), nullptr, TEXT("t_vaar"), GOD},
		{Hendelse::Kaldt, ELyd::Klikk, 0.0f, TEXT(" froze last night"), TEXT(" froze last night"), TEXT("t_kald"), ILLE},
		{Hendelse::Sulten, ELyd::Klikk, 0.0f, TEXT(" is starving"), TEXT(" are starving"), nullptr, ILLE},
		{Hendelse::Uhell, ELyd::Uhell, 0.6f, TEXT(" did not make it to the toilet"), TEXT(" did not make it to the toilet"), TEXT("behov_do"), GUL},
		{Hendelse::Sovnet, ELyd::Gjesp, 0.7f, TEXT(" fell asleep from exhaustion"), TEXT(" fell asleep from exhaustion"), TEXT("behov_sovn"), GUL},
		{Hendelse::Venner, ELyd::Venner, 0.6f, nullptr, nullptr, nullptr, GOD},
		{Hendelse::Forsonet, ELyd::Venner, 0.6f, nullptr, nullptr, nullptr, GOD},
		{Hendelse::Uvenner, ELyd::Uvenner, 0.6f, nullptr, nullptr, nullptr, GUL},
		{Hendelse::Krangel, ELyd::Uvenner, 0.6f, nullptr, nullptr, nullptr, GUL},
		{Hendelse::Trinn, ELyd::Ferdig, 0.8f, nullptr, nullptr, nullptr, GOD},
		{Hendelse::Varsel, ELyd::Farvel, 0.7f, nullptr, nullptr, nullptr, ILLE},
	};
	for (const FVanlig& V : Alle) if (V.Slag == Slag) return &V;
	return nullptr;
}

// Smia og ulvene. Naer er hvor nær kameraet det skjer, fra 0 til 1
void Verkstedlyd(ULyd& Lyd, int32 Hva)
{
	using V = smie::Hendelse; if (Hva == V::Laget || Hva == V::Lappet || Hva == V::Slipt || Hva == V::Hemmelighet) Lyd.Spill(ELyd::Smidd, 0.7f); else if (Hva == V::Brakk || Hva == V::Sprakk) Lyd.Spill(ELyd::Brakk, 0.8f);
}
void Ulvelyd(ULyd& Lyd, int32 Hva, double Naer)
{
	using U = ulv::Hendelse; if (Hva == U::Hyl) Lyd.Spill(ELyd::Ulvehyl, 0.7f); else if (Hva == U::Varsel) Lyd.Spill(ELyd::Varsko, 0.9f); // de to høres over hele bygda
	else if (Hva == U::Skremt || Hva == U::Bitt || Hva == U::Drept || Hva == U::Tok) Lyd.Spill(ELyd::Knurr, 0.8f * Naer); else if (Hva == U::Jaget || Hva == U::Felt) Lyd.Spill(ELyd::Klynk, 0.8f * Naer);
}
}

void ASkog::LesHendelser()
{
	if (Filmen()) klipper::Les(Bygd, Klipp);
	// flere av samme slag blir til én beskjed, se Meld
	bool bVondt = false, bSorg = false; TMap<int32, TArray<FVector2D>> Slitte; for (const Hendelse& H : Bygd.hendelser)
	{
		const auto Om = [&H](FMelding M, bool bPerson = true) { M.Slag = H.slag; if (H.folk > 0) M.Folk.Add(H.folk); if (H.folk > 0 || H.x || H.y) M.Sted = (FVector2D(H.x, H.y) + 0.5) * R; M.bPerson = bPerson; return M; }; // hvem og hvor, så et klikk kan gå dit
		Daglig.Hendt(H, Tid); Skjedd.Add(H.slag); const FString N = UTF8_TO_TCHAR(H.navn.c_str()); const Folk* F = Bygd.Finn(H.folk); const FLinearColor Rosa = Farge(0xff9ab8);
		if (H.slag == Hendelse::Par || H.slag == Hendelse::Fodt || H.slag == Hendelse::Voksen) { Feire(H.x, H.y, H.slag == Hendelse::Par ? Rosa : Farge(Gull)); if (F) Vis.FindOrAdd(F->id).Sprett = 1.0; }
		if (H.slag == Hendelse::Dod) { if (!bSorg) Lyd->Sorg(); bSorg = true; } // én klokke, også når flere dør samtidig
		const FVanlig* V = Vanlig(H.slag); if (V && V->Styrke > 0.0f) Lyd->Spill(V->Lyd, V->Styrke);
		if (H.slag == Hendelse::Talent || H.slag == Hendelse::Mester) { Meld({N + (H.slag == Hendelse::Talent ? TEXT(" has a gift for ") : TEXT(" has mastered ")) + FString(UTF8_TO_TCHAR(person::Fagnavn(static_cast<person::Fag>(H.fag)))).ToLower(), nullptr, Farge(Gull)}); continue; }
		if (H.slag == Hendelse::Delte) { Meld({N + TEXT(" gave a meal to ") + UTF8_TO_TCHAR(H.medNavn.c_str()), nullptr, Farge(0x8ff0b4)}); continue; }
		if (H.slag == Hendelse::Fordel) { Meld(Om({FString(UTF8_TO_TCHAR(H.tekst.c_str())), nullptr, Farge(Gull)})); continue; }
		if (H.slag == Hendelse::Vendte) { Meld({N + TEXT(" has turned over a new leaf"), nullptr, Farge(0x8ff0b4)}); continue; }
		// par og fødsler har to navn hver, og får alltid sin egen beskjed
		if (const FString M = F && H.slag == Hendelse::Par ? Navn(F->partner) : FString(); !M.IsEmpty()) Meld(Om({N + TEXT(" and ") + M + TEXT(" are a couple now"), TEXT("hjerte"), Rosa}));
		else if (const FString A = F && H.slag == Hendelse::Fodt ? Navn(F->mor) : FString(), C = F ? Navn(F->far) : FString(); !A.IsEmpty() && !C.IsEmpty()) Meld(Om({A + TEXT(" and ") + C + TEXT(" had a child: ") + N, TEXT("hjerte"), Rosa}));
		// liv og død: reglene har skrevet teksten, og ingen skal bli borte uten at det sies. bIlle gjør at de går foran i køen
		else if (H.slag == Hendelse::Varsel || H.slag == Hendelse::Dod || H.slag == Hendelse::Nytt || H.slag == Hendelse::Trinn || (H.slag == Hendelse::Kom && !H.tekst.empty()))
		{
			FMelding Ny{UTF8_TO_TCHAR(H.tekst.c_str()), nullptr, H.slag == Hendelse::Varsel ? Farge(0xff8a7c) : Farge(Krem)}; if (Ny.Tekst.IsEmpty()) continue;
			if (H.alvor > 0) Ny.Tone = Farge(0xff8a7c); Ny.bIlle = (H.slag != Hendelse::Nytt && H.slag != Hendelse::Trinn && H.slag != Hendelse::Kom) || H.alvor > 0; Ny.bFast = H.alvor > 1; Ny = Om(Ny); bVondt |= H.alvor > 0 && !H.lyd;
			if (H.slag == Hendelse::Varsel && !N.IsEmpty() && Ny.Tekst.StartsWith(N + TEXT(" is "))) { Ny.Navn.Add(N); if (Ny.Folk.IsEmpty()) Ny.Folk.Add(0); Ny.Hale = Ny.Tekst.Mid(N.Len()); Ny.FlereHale = TEXT(" are ") + Ny.Hale.Mid(4).Replace(TEXT(" and needs "), TEXT(" and need ")); } // dødsfall slås aldri sammen
			Meld(Ny);
		}
		else if (H.slag == Hendelse::Utbygd)
		{
			// huset står på ruten rett over stedet i hendelsen
			const Ting* T = Bygd.Paa(H.x, H.y - 1); const husbygg::Del D = T && T->slag == Slag::Hus ? Bygd.Huset(T->id).siste : husbygg::Del::Ingen; Feire(H.x, H.y, Farge(Gull)); Lyd->Spill(ELyd::Ferdig);
			const FString Navnet = T && T->slag != Slag::Hus ? FString(UTF8_TO_TCHAR(Bygd.Navnet(*T))) : FString(); Meld(Om({!Navnet.IsEmpty() ? T->slag == Slag::Lager ? TEXT("The storage is now a ") + Navnet : Navnet + TEXT(" upgraded") : D == husbygg::Del::Etasje ? TEXT("A house has a new floor") : D == husbygg::Del::Puss || D == husbygg::Del::Stein ? TEXT("A house has new walls") : TEXT("A house has a new room"), TEXT("r_hammer"), Farge(Gull)}, false));
		}
		else if (H.slag == Hendelse::Land) { Feire(H.x, H.y, Farge(Gull)); Meld(Om({N + TEXT(" found ") + Biomfunn[FMath::Clamp(H.biom, 0, ALLE_BIOMER - 1)], TEXT("r_kikkert"), Farge(Gull)}, false)); }
		else if (H.slag == Hendelse::Verksted) { Verkstedlyd(*Lyd, H.hva); Meld(Om({UTF8_TO_TCHAR(H.tekst.c_str()), TEXT("r_hammer_jern"), Farge(H.hva == gard::smie::Hendelse::Brakk || H.hva == gard::smie::Hendelse::Glemt ? 0xff8a7c : 0x8ff0b4)})); }
		else if (H.slag == Hendelse::Ulver) { using U = gard::ulv::Hendelse; const bool bIlle = H.hva == U::Tok || H.hva == U::Bitt || H.hva == U::Drept || H.hva == U::Varsel || (H.hva == U::Slutt && (Bygd.ulver.rapport.tatt || Bygd.ulver.rapport.bitt || Bygd.ulver.rapport.drept >= 0)); Ulvelyd(*Lyd, H.hva, H.x || H.y ? FMath::Clamp(1.0 - FVector2D::Distance((FVector2D(H.x, H.y) + 0.5) * R, Kamera) / 900.0, 0.0, 1.0) : 0.5); if (!H.tekst.empty()) Meld(Om({UTF8_TO_TCHAR(H.tekst.c_str()), TEXT("ulv_u"), Farge(bIlle ? 0xff8a7c : H.hva == U::Hyl ? Gull : 0x8ff0b4), 0.0, bIlle})); }
		else if (H.slag == Hendelse::Sted && H.sted >= 0) { Feire(H.x, H.y, Farge(Gull)); Meld(Om({N + TEXT(" found ") + UTF8_TO_TCHAR(steder::Funnet(static_cast<steder::Slag>(H.sted))), TEXT("r_kikkert"), Farge(Gull)}, false)); }
		else if (H.slag == Hendelse::Undersokt && H.sted >= 0) Meld(Om({H.funn.empty() ? N + TEXT(" had a warm bath and feels well again") : N + TEXT(" brought back ") + UTF8_TO_TCHAR(H.funn.c_str()), TEXT("r_kikkert"), Farge(0x8ff0b4)}));
		else if (H.slag == Hendelse::Kart && H.sted >= 0) Meld(Om({FString(TEXT("An old map shows ")) + UTF8_TO_TCHAR(steder::Funnet(static_cast<steder::Slag>(H.sted))) + TEXT(" to the ") + UTF8_TO_TCHAR(H.funn.c_str()), TEXT("r_kikkert"), Farge(Gull)}, false));
		else if (H.slag == Hendelse::Skole) Meld(Om({UTF8_TO_TCHAR(H.tekst.c_str()), TEXT("r_bok"), Farge(Gull)}));
		else if (H.slag == Hendelse::Bok) Meld(Om({FString(TEXT("The book is full: everything that lives in ")) + Biomfunn[FMath::Clamp(H.biom, 0, ALLE_BIOMER - 1)], TEXT("r_kikkert"), Farge(Gull)}, false));
		// vennskap og uvennskap gjelder to. Det skjer hele tiden, og står på personkortet. Bare nag, hat og fare blir beskjeder, og de har egen tekst (Hendelse::Nytt). Helt i starten er hvert vennskap en nyhet
		else if (const FString To = UTF8_TO_TCHAR(H.medNavn.c_str()); !To.IsEmpty())
		{
			if (Kortrad() && H.slag == Hendelse::Venner) Meld(Om({N + TEXT(" and ") + To + TEXT(" are friends now"), TEXT("venn"), Farge(0x8ff0b4)}));
		}
		else if (H.slag == Hendelse::Slitt || H.slag == Hendelse::Lekk) { TArray<FVector2D>& S = Slitte.FindOrAdd(H.slag); S.Add((FVector2D(H.x, H.y) + 0.5) * R); } // hus har ikke navn, så de telles og meldes samlet under
		else if (V && V->En)
		{
			FMelding Ny{FString(), V->Ikon, Farge(V->Tone)}; Ny.bIlle = V->Tone == ILLE; bVondt |= Ny.bIlle;
			if (!V->Flere) { Ny.Tekst = V->En; Ny.Slag = H.slag; } // gjelder hele bygda
			else { Ny.Hale = V->En; Ny.FlereHale = V->Flere; Ny = Om(Ny); Ny.Navn.Add(N); if (Ny.Folk.IsEmpty()) Ny.Folk.Add(0); } // et navn og en person hører sammen
			Meld(Ny);
		}
	}
	for (const auto& [Slag, Steder] : Slitte)
	{
		const int32 N = Steder.Num(); const bool bLekk = Slag == Hendelse::Lekk; FMelding Ny{bLekk ? N > 1 ? FString::Printf(TEXT("%d roofs leak. Builders can repair them"), N) : FString(TEXT("A roof leaks. A builder can repair it")) : N > 1 ? FString::Printf(TEXT("%d houses are worn"), N) : FString(TEXT("A house is worn")), TEXT("r_hammer"), Farge(bLekk ? 0xff8a7c : 0xffd9a0)};
		Ny.Slag = Slag; Ny.Sted = Steder[0]; Ny.bPerson = false; Ny.bIlle = bLekk; bVondt |= bLekk; Meld(Ny);
	}
	Bygd.hendelser.clear(); if (bVondt) Lyd->Spill(ELyd::Feil, 0.5f);
}
