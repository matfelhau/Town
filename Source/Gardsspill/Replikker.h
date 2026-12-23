#pragma once
// Det folk sier til hverandre når de har fri. Én linje per voksen, og barna deler sine. Høyst 22 tegn, så boblen ikke dekker naboen.
// Slås opp på figur, ikke navn, for et barn som blir voksent får en av disse figurene og et eget navn
#include "CoreMinimal.h"

namespace gard
{
inline const TMap<FString, TArray<const TCHAR*>>& Replikker()
{
	static const TMap<FString, TArray<const TCHAR*>> Alle = {
		// kvinner
		{TEXT("ida"), {TEXT("Two trips? Never!"), TEXT("Race you!"), TEXT("I can lift that."), TEXT("Need a hand?")}},
		{TEXT("ada"), {TEXT("Shh. Fish."), TEXT("Hmph."), TEXT("Too loud."), TEXT("Rain tomorrow.")}},
		{TEXT("rosa"), {TEXT("Soup later?"), TEXT("Eat more!"), TEXT("Needs more salt."), TEXT("Have you eaten today?")}},
		{TEXT("edda"), {TEXT("In my day..."), TEXT("Sit, dear."), TEXT("I knitted you a scarf."), TEXT("My knees say storm.")}},
		{TEXT("liv"), {TEXT("Shh, she sleeps."), TEXT("So peaceful."), TEXT("Listen to the birds."), TEXT("Breathe that air!")}},
		{TEXT("una"), {TEXT("Yes! Yes!"), TEXT("Let's dance!"), TEXT("Best day ever!"), TEXT("Sing with me!")}},
		{TEXT("mira"), {TEXT("SHINY!"), TEXT("Rocks are friends."), TEXT("Is that gold? No."), TEXT("Dirt suits me. Ha!")}},
		{TEXT("freya"), {TEXT("I fear no goose."), TEXT("Onward!"), TEXT("A song for the brave!"), TEXT("My braid? One hour.")}},
		{TEXT("noor"), {TEXT("Look at those stars."), TEXT("I read about that."), TEXT("Tea first, then talk."), TEXT("What if we tried...")}},
		{TEXT("signe"), {TEXT("Fox tracks. Fresh."), TEXT("I know a shortcut."), TEXT("Quiet feet, please."), TEXT("That one is edible.")}},
		{TEXT("yara"), {TEXT("Flowers fix it all."), TEXT("Smell this one!"), TEXT("Grow, little one."), TEXT("I named that bush.")}},
		{TEXT("astrid"), {TEXT("I have a plan."), TEXT("Plan B, then."), TEXT("Lists are lovely."), TEXT("Right on time.")}},
		// menn
		{TEXT("bo"), {TEXT("Sorry, tree."), TEXT("Birdie says hi."), TEXT("Nice woods."), TEXT("Hug?")}},
		{TEXT("ned"), {TEXT("Was that a bear?"), TEXT("It hates me!"), TEXT("Did you hear that?"), TEXT("I found a bug!")}},
		{TEXT("tor"), {TEXT("Hm."), TEXT("Good nails."), TEXT("Solid work."), TEXT("Talk less. Build more.")}},
		{TEXT("finn"), {TEXT("Smell that hay!"), TEXT("Howdy!"), TEXT("Good soil, this."), TEXT("Up before the sun!")}},
		{TEXT("sam"), {TEXT("Guess what I found!"), TEXT("Trade you?"), TEXT("It's in here somewhere"), TEXT("One careful owner!")}},
		{TEXT("jo"), {TEXT("Almost done."), TEXT("Measure twice."), TEXT("Who took my pencil?"), TEXT("It's meant to wobble.")}},
		{TEXT("leo"), {TEXT("Watch this!"), TEXT("Did you see that?"), TEXT("I meant to do that."), TEXT("Bet you can't!")}},
		{TEXT("erik"), {TEXT("Cold? This is nothing."), TEXT("I once met a troll."), TEXT("Long story, that."), TEXT("Beard needs a comb.")}},
		{TEXT("kai"), {TEXT("No rush."), TEXT("Nice spot for a nap."), TEXT("It'll work out."), TEXT("Mind the red shoes.")}},
		{TEXT("omar"), {TEXT("After you, friend."), TEXT("Tell me everything."), TEXT("I wrote a poem."), TEXT("Bread solves most.")}},
		{TEXT("nils"), {TEXT("Knock knock!"), TEXT("Why did the hen..."), TEXT("I tripped. Again."), TEXT("Ha! Good one.")}},
		{TEXT("mateo"), {TEXT("I hear a melody."), TEXT("What a view!"), TEXT("Hold still. Sketching."), TEXT("Look at that light!")}},
		// barn0 til barn7
		{TEXT("barn"), {TEXT("Tag! You're it!"), TEXT("Look, a beetle!"), TEXT("Are we there yet?"), TEXT("Why is the sky blue?"), TEXT("Five more minutes!")}}};
	return Alle;
}

inline const TCHAR* Replikk(const FString& Figur, int32 Nr)
{
	const TArray<const TCHAR*>* L = Replikker().Find(Figur.StartsWith(TEXT("barn")) ? FString(TEXT("barn")) : Figur);
	return L ? (*L)[Nr % L->Num()] : TEXT("Hi!");
}
}
