#include "Replikk.h"

namespace gard::replikk
{
using person::Forhold; using person::Minne; using Trang = behov::Slag;

// Hvem som ville sagt det slik. Har noen en linje som passer dem, bruker de den oftere enn de vanlige
enum Tone { Enhver, Voksen, Barn, Utad, Stille, Modig, Forsiktig };
struct Rad { Emne e; Tone t; const char* tekst; };

// @ er et navn: den andre, eller den det gjelder. Hvert emne har minst én linje uten navn, for lange navn får ikke plass
static const Rad SAGT[] = {
	{Emne::Krangel, Enhver, "Leave me alone!"}, {Emne::Krangel, Enhver, "You never listen!"}, {Emne::Krangel, Barn, "You're mean!"}, {Emne::Krangel, Stille, "Just go away."}, {Emne::Krangel, Modig, "Say that again!"}, {Emne::Krangel, Forsiktig, "Please stop shouting."}, {Emne::Krangel, Utad, "How dare you!"},
	{Emne::KrangelSulten, Enhver, "I'm hungry and cross!"}, {Emne::KrangelSulten, Enhver, "Not on an empty belly!"},
	{Emne::KrangelTrett, Enhver, "I'm too tired for you!"}, {Emne::KrangelTrett, Enhver, "Let me rest, will you!"},
	{Emne::KrangelKald, Enhver, "I'm cold and fed up!"},
	{Emne::Uvenner, Enhver, "Don't talk to me."}, {Emne::Uvenner, Enhver, "We're done, @."}, {Emne::Uvenner, Barn, "You're not my friend!"}, {Emne::Uvenner, Modig, "Stay out of my way."},
	{Emne::Forsonet, Enhver, "I'm sorry, @."}, {Emne::Forsonet, Enhver, "Can we start again?"}, {Emne::Forsonet, Barn, "Friends again?"}, {Emne::Forsonet, Stille, "I was wrong. Sorry."},
	{Emne::Venner, Enhver, "You're a good friend."}, {Emne::Venner, Enhver, "I'm glad I know you."}, {Emne::Venner, Barn, "Want to be friends?"}, {Emne::Venner, Utad, "I like you, @!"},
	{Emne::Par, Voksen, "I love you, @."}, {Emne::Par, Voksen, "I love you."}, {Emne::Par, Stille, "It was always you."}, {Emne::Par, Modig, "Be mine, @!"},

	{Emne::Sulter, Enhver, "I'm starving."}, {Emne::Sulter, Enhver, "I need food. Now."}, {Emne::Sulter, Barn, "My tummy hurts."},
	{Emne::Fryser, Enhver, "I'm freezing."}, {Emne::Fryser, Enhver, "I can't feel my toes."}, {Emne::Fryser, Forsiktig, "I can't stop shaking."},
	{Emne::MaaPaaDo, Enhver, "I really need to go!"}, {Emne::MaaPaaDo, Barn, "I need a wee!"},
	{Emne::Trett, Enhver, "I can barely stand."}, {Emne::Trett, Enhver, "I need some sleep."}, {Emne::Trett, Barn, "I'm not sleepy! Yawn."},
	{Emne::Sulten, Enhver, "I could eat something."}, {Emne::Sulten, Enhver, "My stomach is rumbling"}, {Emne::Sulten, Barn, "Is it dinner time?"},
	{Emne::Skitten, Enhver, "I need a wash."}, {Emne::Skitten, Barn, "Look how muddy I am!"},
	{Emne::Lukter, Enhver, "When did you wash?"}, {Emne::Lukter, Barn, "You smell funny!"}, {Emne::Lukter, Modig, "You stink, @."}, {Emne::Lukter, Forsiktig, "The river is lovely..."},
	{Emne::Kjeder, Enhver, "I could use some fun."}, {Emne::Kjeder, Barn, "I'm bored!"}, {Emne::Kjeder, Utad, "Let's have some fun!"},
	{Emne::Ensom, Enhver, "I've felt so alone."}, {Emne::Ensom, Enhver, "I needed this talk."}, {Emne::Ensom, Barn, "Will you play with me?"},

	{Emne::Drap, Enhver, "I don't feel safe."}, {Emne::Drap, Enhver, "I think about @."}, {Emne::Drap, Barn, "I'm scared."}, {Emne::Drap, Modig, "@ deserved better."},
	{Emne::Sorg, Enhver, "I miss @."}, {Emne::Sorg, Enhver, "I can't stop crying."}, {Emne::Sorg, Enhver, "It's quiet without @."}, {Emne::Sorg, Barn, "Where is @ now?"},
	{Emne::Savn, Enhver, "I miss @."}, {Emne::Savn, Enhver, "I miss my old friend."}, {Emne::Savn, Enhver, "I wonder how @ is."},
	{Emne::Nykommer, Enhver, "Welcome, @!"}, {Emne::Nykommer, Enhver, "Welcome to our town!"}, {Emne::Nykommer, Utad, "A new face! Hello!"}, {Emne::Nykommer, Barn, "Who are you?"},
	{Emne::NyHer, Enhver, "I'm new here."}, {Emne::NyHer, Utad, "Hello! I'm new here."}, {Emne::NyHer, Forsiktig, "Everything is so new."},
	{Emne::Baby, Voksen, "@ is so small!"}, {Emne::Baby, Voksen, "We have a baby!"}, {Emne::Baby, Stille, "I'm a parent now."},
	{Emne::NyttPar, Voksen, "I'm so in love."}, {Emne::NyttPar, Voksen, "@ and I are together."}, {Emne::NyttPar, Voksen, "I'm with @ now!"},
	{Emne::NyVoksen, Voksen, "I'm all grown up now."}, {Emne::NyVoksen, Modig, "No more child's play!"},
	{Emne::Vaar, Enhver, "Spring at last!"}, {Emne::Vaar, Enhver, "We got through winter."}, {Emne::Vaar, Barn, "The snow is gone!"},

	{Emne::TomtMat, Enhver, "No food in storage."}, {Emne::TomtMat, Forsiktig, "What will we eat?"}, {Emne::TomtMat, Enhver, "The food is all gone."},
	{Emne::TomtVed, Enhver, "No wood for the fire."}, {Emne::TomtVed, Forsiktig, "How do we stay warm?"},
	{Emne::LiteMat, Enhver, "We're low on food."}, {Emne::LiteMat, Enhver, "Food is running low."},
	{Emne::LiteVed, Enhver, "Wood is running low."},
	{Emne::VinterMat, Enhver, "Winter food is short."}, {Emne::VinterMat, Enhver, "We need winter food."}, {Emne::VinterMat, Forsiktig, "I fear a hungry winter"},
	{Emne::VinterVed, Enhver, "We need winter wood."}, {Emne::VinterVed, Forsiktig, "I fear a cold winter."},
	{Emne::VinterKlar, Enhver, "We're set for winter."}, {Emne::VinterKlar, Modig, "Let the winter come."}, {Emne::VinterKlar, Barn, "Will it snow soon?"},
	{Emne::IngenSeng, Enhver, "We need more beds."}, {Emne::IngenSeng, Enhver, "We need another house."},

	{Emne::Flort, Voksen, "You look nice today."}, {Emne::Flort, Utad, "Dance with me, @?"}, {Emne::Flort, Forsiktig, "I... like your hair."}, {Emne::Flort, Modig, "Walk with me tonight?"}, {Emne::Flort, Stille, "I saved you a seat."},
	{Emne::Kjaereste, Voksen, "I love you."}, {Emne::Kjaereste, Voksen, "There you are, love."}, {Emne::Kjaereste, Utad, "Kiss me, @!"}, {Emne::Kjaereste, Stille, "Hold my hand."},
	{Emne::Venn, Enhver, "Good to see you!"}, {Emne::Venn, Enhver, "Good to see you, @."}, {Emne::Venn, Barn, "You're my friend!"}, {Emne::Venn, Stille, "I like our talks."},
	{Emne::Uvenn, Enhver, "Oh. It's you."}, {Emne::Uvenn, Enhver, "I don't trust you."}, {Emne::Uvenn, Forsiktig, "What do you want?"}, {Emne::Uvenn, Barn, "I don't like you."},
	{Emne::Glad, Enhver, "Life is good here."}, {Emne::Glad, Utad, "What a lovely day!"}, {Emne::Glad, Enhver, "I'm happy today."}, {Emne::Glad, Barn, "This is the best day!"},
	{Emne::Trist, Enhver, "I feel low today."}, {Emne::Trist, Stille, "Not a good day."}, {Emne::Trist, Barn, "I'm sad."},
};

static const Rad SVAR[] = {
	{Emne::Krangel, Enhver, "Fine by me!"}, {Emne::Krangel, Enhver, "You started it!"}, {Emne::Krangel, Enhver, "Same to you!"}, {Emne::Krangel, Barn, "Am not!"}, {Emne::Krangel, Stille, "Whatever you say."}, {Emne::Krangel, Forsiktig, "Don't shout at me."},
	{Emne::Uvenner, Enhver, "Fine. Goodbye."}, {Emne::Uvenner, Enhver, "I won't miss you."}, {Emne::Uvenner, Barn, "I don't care!"},
	{Emne::Forsonet, Enhver, "I'm sorry too."}, {Emne::Forsonet, Enhver, "Let's forget it."}, {Emne::Forsonet, Enhver, "All is forgiven, @."},
	{Emne::Venner, Enhver, "You too, @."}, {Emne::Venner, Enhver, "I feel the same."}, {Emne::Venner, Barn, "Yes! Let's play!"},
	{Emne::Par, Voksen, "I love you too."}, {Emne::Par, Voksen, "I'm yours, @."},

	{Emne::Sulter, Enhver, "Go and eat something!"}, {Emne::Sulter, Enhver, "Go and eat, @!"}, {Emne::Sulten, Enhver, "Then have some food."}, {Emne::Sulten, Enhver, "The storage has food."},
	{Emne::Fryser, Enhver, "Get by the fire!"}, {Emne::Fryser, Enhver, "Go and get warm, @."},
	{Emne::MaaPaaDo, Enhver, "Then go!"}, {Emne::MaaPaaDo, Barn, "Hee hee!"},
	{Emne::Trett, Enhver, "Get some rest, @."}, {Emne::Trett, Enhver, "Go and lie down."},
	{Emne::Skitten, Enhver, "To the river, then."}, {Emne::Skitten, Enhver, "Well, now you say it."},
	{Emne::Lukter, Enhver, "Is it that bad?"}, {Emne::Lukter, Modig, "Honest work, that is."}, {Emne::Lukter, Forsiktig, "Oh no. Sorry."},
	{Emne::Kjeder, Enhver, "Take a break, then."}, {Emne::Kjeder, Barn, "Let's play tag!"},
	{Emne::Ensom, Enhver, "I'm here, @."}, {Emne::Ensom, Enhver, "You're not alone."},

	{Emne::Drap, Enhver, "Stay close to me."}, {Emne::Drap, Forsiktig, "Don't say it out loud."}, {Emne::Drap, Modig, "Lock your door."},
	{Emne::Sorg, Enhver, "I'm so sorry, @."}, {Emne::Sorg, Enhver, "I'm here for you."}, {Emne::Sorg, Barn, "Do you want a hug?"},
	{Emne::Savn, Enhver, "That must be hard."}, {Emne::Savn, Enhver, "I understand, @."},
	{Emne::Nykommer, Enhver, "Thank you, @!"}, {Emne::Nykommer, Enhver, "Thanks! I like it here"}, {Emne::Nykommer, Forsiktig, "Oh! Hello."},
	{Emne::NyHer, Enhver, "Welcome, @!"}, {Emne::NyHer, Enhver, "You'll like it here."},
	{Emne::Baby, Enhver, "Congratulations!"}, {Emne::Baby, Barn, "Babies are so loud."}, {Emne::NyttPar, Enhver, "I'm happy for you!"}, {Emne::NyttPar, Barn, "Yuck!"},
	{Emne::NyVoksen, Enhver, "How time flies!"}, {Emne::NyVoksen, Barn, "I'll be big too!"}, {Emne::Vaar, Enhver, "At last!"}, {Emne::Vaar, Enhver, "I missed the sun."},

	{Emne::TomtMat, Enhver, "Then we must get some."}, {Emne::TomtMat, Enhver, "We have to get more."}, {Emne::TomtMat, Barn, "But I'm hungry!"},
	{Emne::TomtVed, Enhver, "Someone must chop."}, {Emne::LiteMat, Enhver, "We have to get more."}, {Emne::LiteVed, Enhver, "Someone must chop."},
	{Emne::VinterMat, Enhver, "And winter is close."}, {Emne::VinterMat, Enhver, "Winter is close, too."}, {Emne::VinterVed, Enhver, "It'll be cold nights."}, {Emne::VinterVed, Enhver, "Winter is close, too."},
	{Emne::VinterKlar, Enhver, "We worked hard for it."}, {Emne::VinterKlar, Enhver, "Good. It's close now."},
	{Emne::IngenSeng, Enhver, "I hope we build one."}, {Emne::IngenSeng, Enhver, "A roof would be nice."}, {Emne::StaarFast, Enhver, "That's no good."}, {Emne::StaarFast, Enhver, "What now, then?"}, {Emne::StaarFast, Enhver, "Try something else, @."},
	{Emne::LikerJobb, Enhver, "It shows, @."}, {Emne::LikerJobb, Enhver, "Lucky you!"}, {Emne::MislikerJobb, Enhver, "You need a new job."}, {Emne::MislikerJobb, Enhver, "Poor you, @."}, {Emne::VilHa, Enhver, "You'd be good at it."}, {Emne::VilHa, Enhver, "Why don't you?"},

	{Emne::Flort, Voksen, "Oh, stop it, @."}, {Emne::Flort, Voksen, "You make me blush."}, {Emne::Flort, Utad, "I thought you'd never!"}, {Emne::Flort, Stille, "I'd like that."},
	{Emne::Kjaereste, Voksen, "Come here, you."}, {Emne::Kjaereste, Voksen, "My dear @."}, {Emne::Venn, Enhver, "You too, @!"}, {Emne::Venn, Enhver, "Always a pleasure."},
	{Emne::Uvenn, Enhver, "I didn't miss you."}, {Emne::Uvenn, Enhver, "Hmph."}, {Emne::Uvenn, Modig, "Got a problem?"},
	{Emne::Rival, Enhver, "Try to talk it out."}, {Emne::Rival, Enhver, "That's a shame."}, {Emne::Glad, Enhver, "Good to hear, @."}, {Emne::Glad, Enhver, "I can tell!"},
	{Emne::Trist, Enhver, "Hang in there, @."}, {Emne::Trist, Enhver, "Want to talk about it?"}, {Emne::Trist, Barn, "Do you want a hug?"},
};

// Når det ikke finnes noe å spise eller brenne, ville de vanlige svarene vært galt råd
static const char* const TOMT_SVAR[] = {"There's nothing left.", "There's no food, @."}; static const char* const KALDT_SVAR[] = {"There's no firewood.", "We need firewood, @."};

// Hver figur har sin egen småprat, til når ingen har noe på hjertet. Ingenting her påstår noe om bygda
struct Figur { const char* navn; std::vector<const char*> linjer; };
static const std::vector<Figur>& Figurer()
{
	static const std::vector<Figur> F = {
		// kvinner
		{"ida", {"Two trips? Never!", "Race you!", "I can lift that.", "Need a hand?"}},
		{"ada", {"Shh. Fish.", "Hmph.", "Too loud.", "Mm."}},
		{"rosa", {"Soup later?", "Eat more!", "Needs more salt.", "Have you eaten today?"}},
		{"edda", {"In my day...", "Sit, dear.", "I could knit a scarf.", "Oh, my knees."}},
		{"liv", {"So peaceful.", "Hush. Just listen.", "Breathe that air!"}},
		{"una", {"Yes! Yes!", "Let's dance!", "Tra la la!", "Sing with me!"}},
		{"mira", {"SHINY!", "Rocks are friends.", "Is that gold? No.", "Dirt suits me. Ha!"}},
		{"freya", {"I fear no goose.", "Onward!", "A song for the brave!", "My braid? One hour."}},
		{"noor", {"I like to wonder.", "I read about that.", "Tea first, then talk.", "What if we tried..."}},
		{"signe", {"I like quiet paths.", "I know a shortcut.", "Quiet feet, please.", "I know my mushrooms."}},
		{"yara", {"Flowers fix it all.", "I talk to plants.", "Grow, little one.", "I named that bush."}},
		{"astrid", {"I have a plan.", "Plan B, then.", "Lists are lovely.", "One thing at a time."}},
		// menn
		{"bo", {"Sorry, tree.", "Birdie says hi.", "Nice woods.", "Hug?"}},
		{"ned", {"What was that?", "It hates me!", "Did you hear that?", "I found a bug!"}},
		{"tor", {"Hm.", "Good nails.", "Solid work.", "Talk less. Build more."}},
		{"finn", {"I love the hay smell.", "Howdy!", "Good soil, this.", "Early to rise, me."}},
		{"sam", {"Guess what I found!", "Trade you?", "It's in here somewhere", "One careful owner!"}},
		{"jo", {"Almost done.", "Measure twice.", "Who took my pencil?", "It's meant to wobble."}},
		{"leo", {"Watch this!", "Did you see that?", "I meant to do that.", "Bet you can't!"}},
		{"erik", {"This beard is warm.", "I once met a troll.", "Long story, that.", "Beard needs a comb."}},
		{"kai", {"No rush.", "Nice spot for a nap.", "It'll work out.", "Mind the red shoes."}},
		{"omar", {"After you, friend.", "Tell me everything.", "I wrote a poem.", "Bread solves most."}},
		{"nils", {"Knock knock!", "Why did the hen...", "I tripped. Again.", "Ha! Good one."}},
		{"mateo", {"I hear a melody.", "What a view!", "Hold still. Sketching.", "Look at that light!"}},
		// barn0 til barn7
		{"barn", {"Tag! You're it!", "Look, a beetle!", "Are we there yet?", "Why is the sky blue?", "Five more minutes!"}}};
	return F;
}

// Arbeidet, med samme tall som Jobb: når man liker det, ikke liker det, og heller ville hatt det
static const char* const ARBEID[int(Jobb::Antall)][3] = {
	{"", "", ""}, {"I love chopping wood.", "I hate chopping wood.", "I'd love to chop wood."}, {"I love mining.", "I hate mining.", "I'd love to mine."}, {"I love fishing.", "I hate fishing.", "I'd love to fish."},
	{"I love farming.", "I hate farming.", "I'd love to farm."}, {"I love building.", "I hate building.", "I'd love to build."}, {"I love carrying.", "I hate carrying.", "I'd love courier work."},
	{"I love gathering.", "I hate gathering.", "I'd love to gather."}, {"I love forest work.", "I hate forest work.", "I'd love forest work."}, {"I love exploring.", "I hate exploring.", "I'd love to explore."},
	{"I love smithing.", "I hate smithing.", "I'd love to smith."}, {"I love guard duty.", "I hate guard duty.", "I'd love guard duty."}, {"I love healing.", "I hate healing.", "I'd love to heal."}};

static const char* Fast(Grunn g) // hvorfor man ikke kommer videre
{
	switch (g)
	{
	case Grunn::IngenTraer: return "No trees near here.";
	case Grunn::IngenStein: return "No stone near here.";
	case Grunn::IngenVann: return "No water to fish in.";
	case Grunn::IngenAaker: return "We have no field.";
	case Grunn::IngenTomt: return "Nothing to build.";
	case Grunn::ManglerVed: return "We need wood to build.";
	case Grunn::ManglerStein: return "We need stone to build";
	case Grunn::FulltLager: return "The storage is full.";
	case Grunn::IngenLager: return "We have no storage.";
	case Grunn::ForKaldt: return "The ground is frozen.";
	case Grunn::IngenHytte: return "I have no hut to use.";
	case Grunn::VenterBud: return "The hut is full.";
	case Grunn::FaaTraer: return "Too few trees here.";
	case Grunn::IngenBaer: return "No berries near here.";
	case Grunn::SkogVokser: return "The trees are growing.";
	case Grunn::AltSett: return "I've seen it all.";
	case Grunn::GruveTom: return "The mine is empty.";
	case Grunn::ManglerJern: return "We need iron.";
	case Grunn::ManglerKull: return "We need coal.";
	case Grunn::TrengerOppgave: return "I need a job.";
	default: return nullptr;
	}
}

static const char* Rivaltekst(person::Aarsak a)
{
	switch (a)
	{
	case person::Aarsak::Krangel: return "@ and I quarrelled.";
	case person::Aarsak::Sjalusi: return "I'm jealous of @.";
	case person::Aarsak::Mat: return "@ and I fought. Food.";
	case person::Aarsak::Svik: return "@ betrayed me.";
	case person::Aarsak::Arv: return "@ took our house.";
	case person::Aarsak::Handel: return "@ cheated me.";
	case person::Aarsak::Mork: return "@ looks at me. Always.";
	default: return "I don't like @.";
	}
}

std::vector<Linje> Alle()
{
	std::vector<Linje> l; for (const Rad& r : SAGT) l.push_back({r.e, false, r.tekst}); for (const Rad& r : SVAR) l.push_back({r.e, true, r.tekst});
	for (const char* t : TOMT_SVAR) l.push_back({Emne::Sulter, true, t});
	for (const char* t : KALDT_SVAR) l.push_back({Emne::Fryser, true, t});
	for (const Figur& f : Figurer()) for (const char* t : f.linjer) l.push_back({Emne::Smaaprat, false, t});
	for (int j = 1; j < int(Jobb::Antall); ++j) { l.push_back({Emne::LikerJobb, false, ARBEID[j][0]}); l.push_back({Emne::MislikerJobb, false, ARBEID[j][1]}); l.push_back({Emne::VilHa, false, ARBEID[j][2]}); }
	for (int g = 0; g <= int(Grunn::IngenSyke); ++g) if (const char* t = Fast(Grunn(g))) l.push_back({Emne::StaarFast, false, t});
	for (int a = 0; a < int(person::Aarsak::Antall); ++a) l.push_back({Emne::Rival, false, Rivaltekst(person::Aarsak(a))});
	return l;
}

// ------------------------------------------------ hvem som snakker, og om hva
static const Folk* Finn(const Bygd& b, int id) { for (const Folk& f : b.folk) if (f.id == id) return &f; return nullptr; }
static bool Nettopp(const Bygd& b, const Folk& f, const Folk& m) { return f.utfall.med == m.id && b.tikk >= f.utfall.tikk && b.tikk - f.utfall.tikk <= UTFALL_TIKK; }

const Folk* Snakker(const Bygd& b, const Folk& f)
{
	const auto vaaken = [](const Folk& a) { return a.plan.gjor != Gjor::Sov; }; if (!vaaken(f)) return nullptr;
	const Folk* m = nullptr;
	if (f.fritid == Fritid::Prat && f.med >= 0 && f.bane.empty() && !f.steg && (f.plan.gjor == Gjor::Ingenting || f.plan.gjor == Gjor::Dekk)) m = Finn(b, f.med);
	else if ((m = Finn(b, f.utfall.med)) && (!Nettopp(b, f, *m) || std::abs(m->x - f.x) > UTFALL_RUTER || std::abs(m->y - f.y) > UTFALL_RUTER)) m = nullptr;
	return m && vaaken(*m) ? m : nullptr;
}

// Bare om noe som har hendt de siste dagene
static const Minne* Nylig(const Folk& f, Minne::Slag s, int dag, int dager) { for (size_t i = f.person.historie.size(); i-- > 0;) if (const Minne& h = f.person.historie[i]; h.slag == s && dag - h.dag < dager) return &h; return nullptr; }
static bool KanVelge(const Bygd& b, Jobb j) // om spilleren kan gi noen denne jobben nå
{
	if (j == Jobb::Utforsk) return b.Vokser();
	const Arbeidsplass* a = Bygd::Plassen(j); return !a || !b.Alle(a->slag).empty();
}

std::vector<Sak> Saker(const Bygd& b, const Folk& f, const Folk& m)
{
	std::vector<Sak> s; const int dag = b.Dag(); const auto ny = [&](Emne e, int vekt, const std::string& navn = "", int tall = 0) { s.push_back({e, vekt, navn.empty() ? m.navn : navn, tall}); };
	const auto nivaa = [&](const Folk& a, Trang t) { return behov::Nivaaet(a.behov, t, a.sult); }; const auto lavt = [&](Trang t) { return nivaa(f, t) <= behov::Nivaa::Lavt; };
	const Forhold til = person::Til(f.person, m.id); const int humor = b.Humor(f);

	// det samtalen endte med. En krangel får grunnen med når kroppen har skylden
	if (Nettopp(b, f, m)) switch (f.utfall.slag)
	{
	case Hendelse::Krangel: ny(f.sult < tall::SULT_SPISER ? Emne::KrangelSulten : f.kald() ? Emne::KrangelKald : lavt(Trang::Sovn) ? Emne::KrangelTrett : Emne::Krangel, 100); break;
	case Hendelse::Uvenner: ny(Emne::Uvenner, 100); break;
	case Hendelse::Forsonet: ny(Emne::Forsonet, 100); break;
	case Hendelse::Venner: ny(Emne::Venner, 100); break;
	case Hendelse::Par: ny(Emne::Par, 100); break;
	default: break;
	}

	if (f.sult < tall::SULT_SVAK) ny(Emne::Sulter, 90); else if (f.sult < tall::SULT_SPISER) ny(Emne::Sulten, 40);
	if (f.kald()) ny(Emne::Fryser, 85);
	if (nivaa(f, Trang::Do) <= behov::Nivaa::Kritisk) ny(Emne::MaaPaaDo, 80);
	if (lavt(Trang::Sovn)) ny(Emne::Trett, nivaa(f, Trang::Sovn) <= behov::Nivaa::Kritisk ? 80 : 45);
	if (nivaa(m, Trang::Vask) <= behov::Nivaa::Kritisk) ny(Emne::Lukter, 45);
	if (lavt(Trang::Vask)) ny(Emne::Skitten, 30);
	if (lavt(Trang::Prat)) ny(Emne::Ensom, 35);
	if (lavt(Trang::Moro)) ny(Emne::Kjeder, 30);

	if (const Minne* h = Nylig(f, Minne::Dode, dag, DRAP_DAGER); h && h->tall == int(person::Dodsfall::Drap)) ny(Emne::Drap, 75, h->navn);
	if (person::Sorger(f.person, dag) && !f.person.tapNavn.empty()) ny(f.person.tapDod ? Emne::Sorg : Emne::Savn, dag - f.person.tapDag < NYTT ? 65 : 30, f.person.tapNavn);
	const auto fersk = [&](const Folk& a) { const Minne* h = Nylig(a, Minne::Kom, dag, NYTT); return h && h->dag > 1; }; // de som var her fra starten, er ikke nye
	if (fersk(m) && !fersk(f)) ny(Emne::Nykommer, 55); else if (fersk(f) && !fersk(m)) ny(Emne::NyHer, 50);
	if (const Minne* h = Nylig(f, Minne::Barn, dag, NYTT)) ny(Emne::Baby, 60, h->navn);
	if (const Minne* h = Nylig(f, Minne::Par, dag, NYTT); h && f.partner >= 0 && f.partner != m.id) ny(Emne::NyttPar, 50, h->navn);
	if (!f.barn && Nylig(f, Minne::Voksen, dag, NYTT)) ny(Emne::NyVoksen, 45);

	const int mat = b.Mat(), ved = b.Antall(VED), matdag = b.MatPerDag(), vednatt = b.VedPerNatt(), igjen = b.DagerTilVinter(); const bool vinter = b.Tid() == Aarstid::Vinter;
	if (b.Tid() == Aarstid::Vaar && b.Tid(dag > 1 ? dag - 1 : 1) == Aarstid::Vinter) ny(Emne::Vaar, 60);
	if (!mat) ny(Emne::TomtMat, 70); else if (mat < matdag) ny(Emne::LiteMat, 55);
	if (vinter) { if (!ved) ny(Emne::TomtVed, 70); else if (ved < vednatt) ny(Emne::LiteVed, 55); }
	else if (igjen <= 2 && mat)
	{
		const int dager = b.Vinterdager(); const bool nokMat = mat >= matdag * (igjen + dager), nokVed = ved >= vednatt * dager;
		if (!nokMat) ny(Emne::VinterMat, 45);
		if (!nokVed) ny(Emne::VinterVed, 45);
		if (nokMat && nokVed) ny(Emne::VinterKlar, 30);
	}
	if (int(b.Alle(Slag::Hus).size()) * Bygd::Senger() < int(b.folk.size())) ny(Emne::IngenSeng, 25);
	if (!f.barn && f.plan.gjor == Gjor::Ingenting && Fast(f.grunn)) ny(Emne::StaarFast, 40, "", int(f.grunn));

	if (!f.barn)
	{
		const auto liker = [&](int fag) { return fag > 0 && (f.person.liker[0] == fag || f.person.liker[1] == fag); }; const int naa = int(f.jobb), faget = int(Bygd::Faget(f.jobb)); // numrene er ikke like for alle jobbene
		if (liker(faget)) ny(Emne::LikerJobb, 25, "", naa); else if (naa && f.person.misliker == faget) ny(Emne::MislikerJobb, 40, "", naa);
		if (!liker(faget)) { int vil = 0; for (int fag : f.person.liker) for (int j = 1; !vil && j < int(Jobb::Antall); ++j) if (fag == int(Bygd::Faget(Jobb(j))) && KanVelge(b, Jobb(j))) vil = j; if (vil) ny(Emne::VilHa, 30, "", vil); }
	}

	if (f.partner == m.id) ny(Emne::Kjaereste, 35); else if (person::KanForelske(f.person, f.id, m.person, m.id, dag) && b.KanBliPar(f.id, m.id)) ny(Emne::Flort, 45);
	else if (til >= Forhold::Venn && !b.Familie(f, m)) ny(Emne::Venn, 20); else if (til <= Forhold::Uvenn) ny(Emne::Uvenn, 45);
	for (const auto& [id, k] : f.person.kjente) if (id != m.id && k.nivaa <= Forhold::Uvenn && til > Forhold::Uvenn) if (const Folk* u = Finn(b, id)) { ny(Emne::Rival, 30, u->navn, int(k.aarsak)); break; }
	if (humor >= 70) ny(Emne::Glad, 20); else if (humor <= 30) ny(Emne::Trist, 35);
	std::stable_sort(s.begin(), s.end(), [](const Sak& x, const Sak& y) { return x.vekt > y.vekt; }); ny(Emne::Smaaprat, 10); return s;
}

// ------------------------------------------------ ordene
static uint32_t Rot(uint32_t x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; return x ^ (x >> 16); } // ikke Slump: det som sies, skal ikke endre bygda
static std::string Sett(const char* t, const std::string& navn) { std::string u; for (; *t; ++t) if (*t == '@') u += navn; else u += *t; return u; }
static int Tegn(const std::string& s) { int n = 0; for (const char c : s) n += (c & 0xC0) != 0x80; return n; } // navn kan ha æ, ø og å

static bool Passer(Tone t, const Folk& f)
{
	const auto trekk = [&](person::Akse a) { return f.person.trekk[int(a)]; };
	switch (t)
	{
	case Voksen: return !f.barn;
	case Barn: return f.barn;
	case Utad: return !f.barn && trekk(person::Akse::Selskap) > 0;
	case Stille: return !f.barn && trekk(person::Akse::Selskap) < 0;
	case Modig: return !f.barn && trekk(person::Akse::Mot) > 0;
	case Forsiktig: return !f.barn && trekk(person::Akse::Mot) < 0;
	default: return true;
	}
}

template <size_t N> static std::string Velg(const Rad (&rader)[N], Emne e, const Folk& f, const std::string& navn, uint32_t slump, const std::string& ikke)
{
	std::vector<std::string> alle; for (const Rad& r : rader) if (r.e == e && Passer(r.t, f)) { std::string t = Sett(r.tekst, navn); if (Tegn(t) <= LENGDE && t != ikke) alle.insert(alle.end(), r.t > Voksen || r.t == Barn ? 2 : 1, t); }
	return alle.empty() ? std::string() : alle[slump % alle.size()];
}

static std::string Tekst(const Sak& s, const Folk& f, uint32_t slump, const std::string& ikke)
{
	const auto en = [&](const char* t) { std::string u = Sett(t, s.navn); return Tegn(u) <= LENGDE ? u : std::string(); };
	switch (s.emne)
	{
	case Emne::StaarFast: return en(Fast(Grunn(s.tall)));
	case Emne::LikerJobb: return en(ARBEID[s.tall][0]);
	case Emne::MislikerJobb: return en(ARBEID[s.tall][1]);
	case Emne::VilHa: return en(ARBEID[s.tall][2]);
	case Emne::Rival: return en(Rivaltekst(person::Aarsak(s.tall)));
	case Emne::Smaaprat:
	{
		const std::vector<const char*>* l = nullptr; const std::string hvem = f.barn ? "barn" : f.figur; for (const Figur& x : Figurer()) if (hvem == x.navn) l = &x.linjer;
		return l ? (*l)[slump % l->size()] : "Hello!";
	}
	default: return Velg(SAGT, s.emne, f, s.navn, slump, ikke);
	}
}

static std::string Svar(const Bygd& b, const Ord& paa, const Folk& f, const Folk& m, uint32_t slump)
{
	const auto en = [&](const char* const (&l)[2]) { const std::string t = Sett(l[slump % 2], m.navn); return Tegn(t) <= LENGDE ? t : Sett(l[0], m.navn); };
	if ((paa.emne == Emne::Sulter || paa.emne == Emne::Sulten) && !b.Mat()) return en(TOMT_SVAR);
	if (paa.emne == Emne::Fryser && !b.Antall(VED)) return en(KALDT_SVAR);
	const bool krangel = paa.emne <= Emne::KrangelKald; return Velg(SVAR, krangel ? Emne::Krangel : paa.emne, f, m.navn, slump, "");
}

const Ord* Taler::Si(const Bygd& b, const Folk& f, int tur)
{
	const Folk* m = Snakker(b, f); if (!m) return nullptr;
	Ord& for_ = sist[f.id]; if (for_.tur == tur && for_.med == m->id) return &for_; // står stille til turen er over
	if (sist.size() > b.folk.size() * 2 + 8) { const Ord egen = for_; std::erase_if(sist, [&](const auto& x) { return !Finn(b, x.first); }); std::erase_if(eget, [&](const auto& x) { return !Finn(b, x.first); }); std::erase_if(tatt, [&](const auto& x) { return tur - x.second > HVILE; }); sist[f.id] = egen; }
	Ord& o = sist[f.id]; const uint32_t slump = Rot(uint32_t(f.id) * 7919u + uint32_t(tur) * 104729u + uint32_t(b.Dag()) * 31u);
	const auto a = sist.find(m->id); const Ord* hoert = a != sist.end() && a->second.med == f.id && a->second.tur == tur - 1 ? &a->second : nullptr;
	Ord ny; ny.tur = tur; ny.med = m->id;
	if (hoert && !hoert->svar && hoert->emne != Emne::Smaaprat) if (std::string t = Svar(b, *hoert, f, *m, slump); !t.empty()) { ny.emne = hoert->emne; ny.svar = true; ny.vekt = hoert->vekt; ny.tekst = std::move(t); o = std::move(ny); return &o; }
	// det viktigste først. Så trekkes det om, og det som betyr mest, kommer oftest. Det som nettopp ble sagt, kan vente når det finnes noe annet
	std::vector<Sak> alle = Saker(b, f, *m); const auto sagt = [&](const Sak& s) { return (o.med == m->id && o.emne == s.emne) || (hoert && hoert->emne == s.emne && s.emne != Emne::Smaaprat); };
	std::vector<Sak> kan; for (const Sak& s : alle) if (!sagt(s)) kan.push_back(s);
	if (kan.empty()) kan = alle;
	const auto nylig = [&](int hvem, Emne e) { const auto x = tatt.find({hvem, int(e)}); return x != tatt.end() && tur - x->second < HVILE; };
	const auto tyngde = [&](const Sak& s) { int n = s.vekt * s.vekt; if (s.emne != Emne::Smaaprat) { if (nylig(f.id, s.emne)) n /= 20; if (nylig(-1, s.emne)) n /= 3; } return std::max(1, n); };
	size_t i = 0; if (kan[0].vekt < VIKTIG) { int sum = 0; for (const Sak& s : kan) sum += tyngde(s); int n = int(slump % uint32_t(sum)); while (i + 1 < kan.size() && (n -= tyngde(kan[i])) >= 0) ++i; }
	std::string t = Tekst(kan[i], f, slump >> 8, eget[f.id]); if (t.empty()) { i = kan.size() - 1; t = Tekst(kan[i], f, slump >> 8, ""); } // lange navn
	tatt[{f.id, int(kan[i].emne)}] = tatt[{-1, int(kan[i].emne)}] = tur; eget[f.id] = t;
	ny.emne = kan[i].emne; ny.vekt = kan[i].vekt; ny.tekst = std::move(t); o = std::move(ny); return &o;
}
}
