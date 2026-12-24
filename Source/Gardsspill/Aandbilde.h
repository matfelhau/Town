// Tegnene fra byens ånd på kartet: fuglen som lander, drømmen over den som sover, og varselet i bålet. Bildene kommer fra Verktoy/aand.js.
// Kjenner ingen regler: den som kaller, sier hvor det skjer, hva tegnet viser, og hvor lenge siden det begynte. Alt regnes ut av Alder, så ingenting lagres.
#pragma once

#include "CoreMinimal.h"

class UPensel;

struct FAandbilde
{
	enum class EFugl : uint8 { Hvit, Svart };
	enum class EDrom : uint8 { Brann, TomtLager, GammelVenn, LangtBord };
	enum class EVarsel : uint8 { Ulv, Sverd, Tre };
	struct FNaa
	{
		UPensel* P = nullptr; FVector2D Sted = FVector2D::ZeroVector; // der fuglen sitter, hodet til den som sover (eller mønet på huset), eller midt i bålet
		double Alder = 0.0, Varer = 12.0;     // sekunder siden det begynte, og hvor lenge det skal vises. Er Alder utenfor, tegnes ingenting
		FLinearColor Lys = FLinearColor::White; // lyset på stedet. Bare fuglen farges av det
		int32 Fro = 0;                        // hvilken side fuglen kommer fra
		bool bVinter = false;
	};
	static constexpr double INN = 2.4, UT = 2.0; // sekunder fuglen bruker på å komme og dra

	static void Fugl(const FNaa& N, EFugl Slag);
	/** Den er landet, så folk kan se på den. */
	static bool Sitter(const FNaa& N) { return N.Alder >= INN && N.Alder <= N.Varer - UT; }
	/** Figur er den som drømmer, og Annen den hen drømmer om, begge som FVis::Figur. Tegnes etter alt som står. */
	static void Drom(const FNaa& N, EDrom Slag, const FString& Figur, const FString& Annen);
	/** Tegnes rett etter bålet, i stedet for de vanlige flammene. */
	static void Varsel(const FNaa& N, EVarsel Slag);
	/** Hvor sterkt varselet lyser nå, fra 0 til 1, til ASkog::Lys. */
	static double Lyser(const FNaa& N);

private:
	static void Glitter(const FNaa& N, FVector2D Om, FVector2D Vidde, int32 Antall, double Styrke);
};
