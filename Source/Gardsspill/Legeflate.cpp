// Legehytta på skjermen: panelet med sengene, linjen som sier hvordan det står til, og såret på personkortet.
// Reglene står i Kjerne/Lege.* og Kjerne/Legevakt.cpp. Den syke og legen velger selv; spilleren velger bare hvem som er lege
#include "Tegnehjelp.h"

using namespace gard;
using namespace tegning;

namespace
{
constexpr double SENGBREDDE = 143.0, SENGHOYDE = 26.0, SENGTOPP = 86.0; // to senger i hver rad
const FLinearColor Svak = UPensel::Farge(0x8f9cc4), Daarlig = UPensel::Farge(0xff8a7c), Bra = UPensel::Farge(0x8ff0b4);
FString Ord(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
}

FVector2D ASkog::Legemaal() const { return FVector2D(304.0, SENGTOPP + (lege::SENGER + 1) / 2 * (SENGHOYDE + 3.0) + 34.0); }
ASkog::FBoks ASkog::Sengeboks(int32 I) const { return {Hytteboks().Sted + FVector2D(9.0 + I % 2 * (SENGBREDDE + 2.0), SENGTOPP + I / 2 * (SENGHOYDE + 3.0)), FVector2D(SENGBREDDE, SENGHOYDE)}; }
FLinearColor ASkog::Saarfarge(const Folk& F) const { return F.saar.betent || lege::Trinnet(F.saar) == lege::Trinn::Livsfarlig ? Daarlig : lege::Trinnet(F.saar) == lege::Trinn::Dypt ? Farge(Gull) : Farge(Krem); }

FString ASkog::Legelinje(const Ting& T, FLinearColor& Tone) const // linjen under navnet
{
	const int32 Ligger = static_cast<int32>(Bygd.Pasienter(T.id).size()); int32 Trenger1 = 0; for (const Folk& F : Bygd.folk) Trenger1 += Bygd.Sengeliggende(F);
	if (!Trenger1) { Tone = Bra; return TEXT("Nobody needs care"); }
	Tone = Bygd.Leger(T.id).empty() ? Daarlig : Farge(Krem); if (Bygd.Leger(T.id).empty()) return FString::Printf(TEXT("%d %s care, but there is no healer"), Trenger1, Trenger1 == 1 ? TEXT("person needs") : TEXT("people need"));
	return FString::Printf(TEXT("%d of %d in bed here, %d cared for today"), Ligger, Trenger1, T.mengde);
}

void ASkog::TegnLegepanel(const Ting& T, FVector2D H)
{
	P->Tekst(TEXT("The sick and wounded choose to come here"), H + FVector2D(10, 73), Svak); const std::vector<int> Hvem = Bygd.Pasienter(T.id);
	for (int32 I = 0; I < lege::SENGER; ++I)
	{
		const FBoks K = Sengeboks(I); const Folk* F = I < static_cast<int32>(Hvem.size()) ? Bygd.Finn(Hvem[I]) : nullptr; const bool bO = F && K.Har(TilFlate(Mus)); P->Panel(K.Sted, K.Str, bO ? Farge(0x3a4f86) : Farge(Panelfarge, F ? 1.0f : 0.5f), 0.0);
		if (!F) { P->Tekst(TEXT("Empty bed"), K.Sted + FVector2D(29, 8), Svak); continue; }
		Ansikt(*F, K.Sted + FVector2D(2, 2), 22, Farge(0x3a4f86)); P->Tekst(Ord(F->navn), K.Sted + FVector2D(29, 3), Farge(Krem));
		const bool bFeber = F->syk.tyngde > F->saar.dybde; const sykdom::Trinn Tr = sykdom::Trinnet(F->syk); P->Tekst(bFeber ? Ord(sykdom::Navn(Tr)) : Ord(lege::Navn(F->saar)), K.Sted + FVector2D(29, 14), !bFeber ? Saarfarge(*F) : Tr == sykdom::Trinn::Feber ? Farge(Gull) : Daarlig); if (F->stelt) P->Tekst(TEXT("cared for"), K.Sted + FVector2D(K.Str.X - 5, 3), Bra, 1.0, 1.0);
	}
}
bool ASkog::Sengeklikk() // et klikk på en som ligger der, åpner kortet til hen
{
	const Ting* T = Hytta(); if (!T || T->slag != Slag::Legehytte) return false;
	const std::vector<int> Hvem = Bygd.Pasienter(T->id); for (int32 I = 0; I < static_cast<int32>(Hvem.size()); ++I) if (Sengeboks(I).Har(TilFlate(Mus))) { Hytte = 0; Velg(Hvem[I], false); return true; }
	return false;
}
// Den som ligger i en seng, eller steller en som gjør det, er inne i hytta
bool ASkog::IHuset(const Folk& F) const
{
	if ((F.plan.gjor != Gjor::Sov && !(F.plan.gjor == Gjor::Arbeid && F.plan.jobb == Jobb::Lege)) || !F.bane.empty() || F.steg) return false;
	const auto I = Bygd.ting.find(F.plan.maal); return I != Bygd.ting.end() && (I->second.slag == Slag::Hus || I->second.slag == Slag::Legehytte);
}
