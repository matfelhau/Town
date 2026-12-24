// Hjelperne alle selvtestene deler. Tas med øverst inne i funksjonen som lager en test, for de bruker this. Prøvene legger steg i Steg, og hvert steg svarer true når det er ferdig
	[[maybe_unused]] const auto Skjerm = [this](double X, double Y) { return (FVector2D(X, Y) * R - Kamera) * Zoom + Vindu * 0.5; };
	[[maybe_unused]] const auto Finn = [this](const char* N) -> Folk* { for (Folk& F : Bygd.folk) if (F.navn == N) return &F; return nullptr; };
	[[maybe_unused]] const auto Naer = [this](Slag S, FVector2D Til) -> const Ting* { const Ting* Best = nullptr; double D = 1e9; for (auto& [Id, T] : Bygd.ting) { const double A = FVector2D::Distance(FVector2D(T.x, T.y), Til); if (T.slag == S && A < D) { D = A; Best = &T; } } return Best; };
	// steder ved startstedet, regnet fra bålet. Tallene er som i den gamle dalen, der bålet sto på 21, 17
	[[maybe_unused]] const auto Sted = [this](double X, double Y) { const FIntPoint B = Rute(Hjem()); return FVector2D(X + B.X - 21, Y + B.Y - 17); };
	[[maybe_unused]] const auto Vent = [this](double S) { Steg.Add([this, S] { return Stegtid > S; }); };
	[[maybe_unused]] const auto Ta = [this](const TCHAR* N) { Steg.Add([this, N = FString(N)] { Bilde(*N); return true; }); };
	// klikker på kortet til en person, og så rett på en ting i verden
	[[maybe_unused]] const auto Klikk = [this] { Trykk(); Slipp(); };
	// portrettet nederst, eller ansiktet i folkelisten når bygda er stor
	[[maybe_unused]] const auto TilPortrett = [this](int32 Id) { if (!Kortrad() && Apent != EPanel::Folk) Folkeknapp(FOLK); FVector2D M(-1, -1); bool bFant = Portrett(Id, M); if (!bFant && Apent == EPanel::Folk) for (Rull = 0.0; !(bFant = Portrett(Id, M)) && Rull < Folkeliste().Maks;) Rull = FMath::Min(Rull + 29.0, Folkeliste().Maks); /* ruller til ansiktet synes */ Mus = M * Flateskala(); return bFant; };
	[[maybe_unused]] const auto Kort = [=, this](const char* N) { Steg.Add([=, this] { TilPortrett(Finn(N)->id); Klikk(); Sjekk(*FString::Printf(TEXT("panelet til %s er åpent"), UTF8_TO_TCHAR(N)), Valgt == Finn(N)->id); return true; }); };
	[[maybe_unused]] const auto Gi = [=, this](const char* N, TFunction<FVector2D()> Hvor, Jobb J, const TCHAR* Bildenavn)
	{
		TSharedRef<FVector2D> Foer = MakeShared<FVector2D>(-1, -1); Kort(N);
		// i et lite vindu kan panelet ligge over det man skal klikke på. Da flyttes kartet litt, slik en spiller ville gjort, og tilbake etterpå
		Steg.Add([=, this] { const FVector2D M = Hvor(); if (Foer->X < 0.0 && PaaFlate(Skjerm(M.X, M.Y))) { *Foer = Kameramal; Kameramal = M * R - FVector2D(Vindu.X * 0.25 / Zoom, 0.0); } Mus = FMath::Lerp(Mus, Skjerm(M.X, M.Y), 0.12); return Stegtid > (Foer->X < 0.0 ? 0.8 : 1.6); });
		if (Bildenavn) Ta(Bildenavn);
		Steg.Add([=, this] { const FVector2D M = Hvor(); Mus = Skjerm(M.X, M.Y); Klikk(); Sjekk(*FString::Printf(TEXT("%s fikk oppgaven %s ved klikk i verden"), UTF8_TO_TCHAR(N), UTF8_TO_TCHAR(Bygd::Tekst(J))), Finn(N)->jobb == J && !Valgt); Mus = FVector2D(Vindu.X * 0.5, 4); if (Foer->X >= 0.0) Kameramal = *Foer; return true; });
	};
	// velger jobben fra ikonene i panelet
	[[maybe_unused]] const auto GiIkon = [=, this](const char* N, Jobb J, const TCHAR* Bildenavn)
	{
		Kort(N);
		Steg.Add([=, this] { int32 I = 0; while (Jobbvalg(I) != J) ++I; const FBoks K = Jobbknapper()[I]; Mus = FMath::Lerp(Mus, (K.Sted + K.Str * 0.5) * Flateskala(), 0.12); return Stegtid > 0.8; });
		if (Bildenavn) Ta(Bildenavn);
		Steg.Add([=, this] { Klikk(); Sjekk(*FString::Printf(TEXT("%s fikk oppgaven %s fra panelet"), UTF8_TO_TCHAR(N), UTF8_TO_TCHAR(Bygd::Tekst(J))), Finn(N)->jobb == J && !Valgt); Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	};
	// nærmeste åpne sted til bygget, så testen ikke avhenger av hvor trærne vokser
	[[maybe_unused]] const auto Plass = [=, this](Slag S) { int B, H; Bygd::Storrelse(S, B, H); FVector2D Best(0, 0); double D = 1e9; const FIntPoint C = Rute(Hjem()); for (int32 Y = C.Y - 24; Y < C.Y + 24; ++Y) for (int32 X = C.X - 32; X < C.X + 32; ++X) { const FVector2D M(X + B * 0.5, Y + H * 0.5); const double A = FVector2D::Distance(M, Sted(25, 17)) + (FMath::Abs(M.X - C.X - 0.5) < 3.6 && FMath::Abs(M.Y - C.Y - 0.5) < 2.6 ? 20.0 : 0.0); bool bTrangt = false; for (const int Id : Bygd.Alle(Slag::Hus)) { const Ting& T = Bygd.ting.at(Id); if (FMath::Abs(T.x - X) < 5 && FMath::Abs(T.y - Y) < 6) bTrangt = true; } // luft mellom husene
		if (A < D && !bTrangt && Bygd.KanBygge(S, X, Y)) { D = A; Best = M; } } return Best; };
	[[maybe_unused]] TSharedRef<FVector2D> Hus = MakeShared<FVector2D>(0, 0);
	[[maybe_unused]] const auto Peker = [this](const FBoks& K) { Mus = (K.Sted + K.Str * 0.5) * Flateskala(); };
	[[maybe_unused]] const auto Tilbygg = [=, this](Slag S) { if (Apent != EPanel::Bygg) { Peker(Byggknapp()); Klikk(); } int32 I = 0; while (Byggverk[I].Slag != S) ++I; Peker(Byggboks(BYGGFANE + Byggverk[I].Fane)); Klikk(); Peker(Byggboks(BYGGVERK + I)); return ByggUnder(Mus) == BYGGVERK + I; }; // åpner menyen på riktig fane, og peker på bygningen
	[[maybe_unused]] const auto Sett = [=, this](Slag S, TFunction<FVector2D()> Finnsted, const TCHAR* Bildenavn)
	{
		Steg.Add([=, this] { *Hus = Finnsted(); return true; });
		Steg.Add([=, this] { Sjekk(TEXT("bygningen ligger i byggemenyen"), Tilbygg(S)); Trykk(); return true; });
		Steg.Add([=, this] { Mus = FMath::Lerp(Mus, Skjerm(Hus->X, Hus->Y), 0.12); return Stegtid > 0.8; });
		if (Bildenavn) Ta(Bildenavn);
		Steg.Add([=, this] { const size_t For = Bygd.ting.size(); Mus = Skjerm(Hus->X, Hus->Y); Slipp(); Sjekk(*FString::Printf(TEXT("byggverk %d kom på plass"), static_cast<int32>(S)), Bygd.ting.size() > For); Mus = FVector2D(Vindu.X * 0.5, 4); return true; });
	};
	// et døgn går på sju og et halvt sekund, uansett hvor langt det er i spillet
	[[maybe_unused]] const auto TilDet = [=, this](const TCHAR* Navn, double Maks, TFunction<bool()> Ferdig) { Steg.Add([=, this] { Fart = 24 * DOGN / 1800; if (Ferdig()) { Sjekk(Navn, true); Fart = 1; return true; } if (Stegtid > Maks) { Sjekk(Navn, false); Fart = 1; return true; } return false; }); };
	// å dra med musa stopper der landet slutter, uansett hvor lenge man drar og hvor langt ute man er
	[[maybe_unused]] const auto DraUt = [=, this](const TCHAR* Nr)
	{
		for (const double Z : {4.0, 1.0}) for (const FVector2D Vei : {FVector2D(1, 0), FVector2D(-1, 0), FVector2D(0, 1), FVector2D(0, -1)})
		{
			Steg.Add([this, Z] { Zoommal = Z; Kameramal = Hjem(); Dra = EDra::Ingen; return Stegtid > 1.0; });
			Steg.Add([this, Z, Vei] { Dra = EDra::Kart; Dragsted = Mus + Vei * 400.0; if (Stegtid < 1.5) return false; Dra = EDra::Ingen; const FVector2D A = TilVerden(FVector2D::ZeroVector), C = TilVerden(Vindu); Sjekk(*FString::Printf(TEXT("man kan ikke dra ut av kartet, retning %.0f %.0f, zoom %.0f"), Vei.X, Vei.Y, Z), SerKjent(Kamera, Zoom * 0.95) && A.X >= -KANT * R - 0.01 && A.Y >= -KANT * R - 0.01 && C.X <= (Bygd.B + KANT) * R + 0.01 && C.Y <= (Bygd.H + KANT) * R + 0.01); return true; });
			if (Vei.X > 0.0) Ta(*(FString(Nr) + (Z > 1.0 ? TEXT("b_dratt_naer") : TEXT("c_dratt_langt_ute"))));
		}
	};

	[[maybe_unused]] const auto Naermere = [this](TFunction<bool(const Folk&)> Hvem) { Steg.Add([this, Hvem] { for (const Folk& F : Bygd.folk) if (Hvem(F)) if (const FVis* V = Vis.Find(F.id)) { Kameramal = V->Sted - FVector2D(0, 20); break; } Zoommal = 4.0; return Stegtid > 0.9; }); };

	// alle biomene på det samme stedet: bakken byttes ut, trærne tynnes ut slik de står der, og så settes bygda tilbake
	[[maybe_unused]] const auto Biomer = [=, this](const TCHAR* Fornavn)
	{
		TSharedRef<gard::Bygd> Spart = MakeShared<gard::Bygd>(); Steg.Add([=, this] { *Spart = Bygd; Zoommal = UTSIKT; Kameramal = Hjem() + FVector2D(13, 4) * R; return true; });
		for (int32 I = 0; I < ALLE_BIOMER; ++I) { Steg.Add([=, this] { Bygd = *Spart; for (int32 Y = Kjentland.Min.Y; Y < Kjentland.Max.Y; ++Y) for (int32 X = Kjentland.Min.X; X < Kjentland.Max.X; ++X) Bygd.biom[static_cast<size_t>(Y) * Bygd.B + X] = static_cast<uint8_t>(I); gard::Juks::Traerne(Bygd); return true; }); Vent(0.6); Ta(*FString::Printf(TEXT("%s_biom_%02d"), Fornavn, I)); }
		Steg.Add([=, this] { Bygd = *Spart; Kameramal = Hjem(); return true; }); Vent(0.6);
	};
