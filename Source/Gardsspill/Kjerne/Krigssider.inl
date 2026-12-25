// Sidene om å gå til krig og om skatt. Hører til Byskjerm.cpp
static void Punkt(Tegner& t, double x, double br, double& y, const std::string& ord, uint32_t f) { t.Flate(x + 2, y + 4, 3, 3, f); y = t.Avsnitt(ord, x + 13, y, br - 13, f) + 2; }

// Hva vi vil, hva vi vet og hvem som går til venstre, og hva hver voksen mener til høyre
static void Krigen(Tegner& t, const Valg& q, const Krigsside& p)
{
	const double x = t.s.x + 14, br = 290, xh = x + br + 18, brh = t.s.x + t.s.b - 14 - xh, bunn = t.s.y + t.s.h - 32; double y = t.s.y + 38; const auto punkt = [&](const std::string& ord, uint32_t f) { Punkt(t, x, br, y, ord, f); };
	t.Ord("What we want", x, y + 4, GULL); t.Knapp(KRIG_MAAL, "Their goods", x + br - 192, y, 94, 18, true, FLATE, {}, p.maal == 0); t.Knapp(KRIG_MAAL + 1, "Tribute", x + br - 94, y, 94, 18, true, FLATE, {}, p.maal == 1); y += 23;
	punkt(p.maal ? "If we win, they give us a share of what they have every season" : "If we win, we carry home all we can, and leave them alone", KREM);
	y += 4; t.Ord("Why", x, y, GULL); y += 15; if (p.urett.empty()) punkt("They have done nothing to us", ORANSJE); for (const std::string& l : p.urett) punkt(l, ROSA);
	y += 4; t.Ord("Who goes", x, y, GULL); y += 15; std::string hvem; for (size_t i = 0; i < p.gaar.size(); ++i) hvem += (i ? i + 1 == p.gaar.size() ? " and " : ", " : "") + p.gaar[i];
	punkt(hvem.empty() ? "No one, as things are now" : hvem, hvem.empty() ? ROSA : BRA); punkt(p.alder > 6 ? "About " + std::to_string(p.krigere) + " could fight there " + Dager(p.alder) + " ago. That may have changed" : "About " + std::to_string(p.krigere) + " can fight there", p.alder > 6 || p.krigere > int(p.gaar.size()) ? ORANSJE : KREM);
	y += 4; t.Ord("What it means", x, y, GULL); y += 15; punkt("Some may not come back, and those who lose someone there will hate us", KREM); if (p.venner) punkt("Their friends will trust us less too", ORANSJE);
	Stemmene(t, xh, brh, p.stemmer, p.ja, p.nei, q.stemme); const std::string& nei = p.hvorfor;
	t.Knapp(TILBAKE, "Back", x, bunn, 70, 22); t.Knapp(TEGNET, "Send a sign", x + 76, bunn, 90, 22); t.Ord(!nei.empty() ? nei : p.frist > 0 ? "They go in " + Dager(p.frist) + " if most still want to" : "It takes " + Dager(p.reise) + " to walk there", x + 176, bunn + 6, nei.empty() ? SVAK : GULL); t.Knapp(KRIG_DRA, "Go to war", t.s.x + t.s.b - 114, bunn, 100, 22, nei.empty(), KRIG, nei);
}

// Hva de betaler og hvordan de har det til venstre, og hva hver voksen her mener til høyre
static void Skatten(Tegner& t, const Valg& q, const Skatteside& p)
{
	static constexpr const char* TRINN[] = {"A little", "A fair share", "A lot"}; static constexpr struct { int fra; const char* ord; uint32_t farge; } URO[] = {{75, "Ready to rise against us", ROD}, {50, "Angry", ORANSJE}, {25, "Uneasy", GULL}, {0, "Calm", BRA}};
	const double x = t.s.x + 14, br = 290, xh = x + br + 18, brh = t.s.x + t.s.b - 14 - xh, bunn = t.s.y + t.s.h - 32; double y = t.s.y + 38; const auto punkt = [&](const std::string& ord, uint32_t f) { Punkt(t, x, br, y, ord, f); };
	t.Ord("What we ask for", x, y, GULL); y += 16; for (int i = 0; i < 3; ++i) t.Knapp(SKATT_TRINN + i, TRINN[i], x + i * 98.0, y, 94, 20, p.kan[i], FLATE, "Most of the adults say no", p.trinn == i); y += 28;
	const bool gitt = p.gods[Mat] + p.gods[Ved] + p.gods[Stein] > 0; t.Ord("Last season", x, y, SVAK); if (gitt) t.Varer(p.gods, x + 82, y, BRA); else t.Ord("Nothing yet", x + 82, y, KREM); y += 15; t.Ord("Next in", x, y, SVAK); t.Ord(p.sluttet ? "They have stopped paying" : Dager(p.neste), x + 82, y, p.sluttet ? ROSA : KREM); y += 22;
	int u = 0; while (URO[u].fra > p.uro) ++u; t.Ord("How they feel", x, y, GULL); t.Ord(URO[u].ord, x + br, y, URO[u].farge, 1); y += 16; t.Flate(x, y, br, 5, STREK); t.Flate(x, y, br * p.uro / 100, 5, URO[u].farge); for (const int i : {25, 50, 75}) t.Flate(x + br * i / 100, y - 1, 1.5, 7, MORKT); y += 11;
	for (const auto& g : p.grunner) punkt(g.ord, g.opp ? ROSA : BRA); punkt(p.alder ? "This is " + Dager(p.alder) + " old. Send someone to see how they are" : "We heard this today", p.alder > 6 ? ORANSJE : SVAK);
	y += 4; t.Ord("What can happen", x, y, GULL); y += 15; punkt(p.sluttet ? "If they are still this angry in " + Dager(p.neste) + ", they rise against us. Ask for less, or send them a gift" : "Angry people give us half. If it gets worse, they stop paying, and then they rise against us", p.sluttet ? ROSA : KREM);
	Stemmene(t, xh, brh, p.stemmer, p.ja, p.nei, q.stemme, "Keep it as it is?"); t.Knapp(TILBAKE, "Back", x, bunn, 70, 22); t.Knapp(TEGNET, "Send a sign", x + 76, bunn, 90, 22); t.Knapp(SKATT_SLUTT, "Let them go free", t.s.x + t.s.b - 134, bunn, 120, 22);
}
