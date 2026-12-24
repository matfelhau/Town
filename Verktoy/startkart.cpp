// Kjør fra prosjektroten etter bygging med Kjerne/*.cpp. Argumentet er antall kart fra frø 1.
#include "../Source/Gardsspill/Kjerne/Bygd.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <iostream>
#include <string_view>
using namespace gard;

constexpr int RADIUS=12, MANGLER=1000000;
enum { Vann, Stein, Baer, Skog, Hus, Antall };
static const char* navn[]={"vann","stein","bær","skog","hustomter"};
struct Kartmaal { int fro; std::array<int,Antall> verdi; double sum=0; };

// Ruter fra bålet i åtte retninger, uten omveier. Bygg må være lovlige før rydding.
// Hus teller alternative plasseringer, ikke hvor mange som kan bygges samtidig.
static Kartmaal Maal(int fro)
{
	Bygd g; g.NyVerden(fro);
	const auto& b=g.ting.at(g.Alle(Slag::Baal).at(0));
	Kartmaal m{fro,{MANGLER,MANGLER,MANGLER,MANGLER,0}};
	auto& v=m.verdi;
	for (int y=0; y<g.H; ++y) for (int x=0; x<g.B; ++x)
	{
		const int d=std::max(std::abs(x-b.x),std::abs(y-b.y));
		if (g.vann[y*g.B+x]) v[Vann]=std::min(v[Vann],d);
		if (const Ting* t=g.Paa(x,y))
		{
			if (t->slag==Slag::Berg) v[Stein]=std::min(v[Stein],d);
			if (t->slag==Slag::Tre) v[Skog]=std::min(v[Skog],d);
		}
		if (d<=RADIUS && g.KanBygge(Slag::Hus,x,y)) ++v[Hus];
	}
	// Bær sankes i skog. Finn nærmeste lovlige hytte med nok voksne trær.
	const Slag h=Slag::Sankerhytte;
	for (int d=0; d<std::max(g.B,g.H) && v[Baer]==MANGLER; ++d)
		for (int y=b.y-d; y<=b.y+d && v[Baer]==MANGLER; ++y) for (int x=b.x-d; x<=b.x+d; ++x)
		{
			if (std::max(std::abs(x-b.x),std::abs(y-b.y))!=d || !g.Kjent(x,y)) continue;
			if (g.KanBygge(h,x,y) && g.Skogen(h,x,y).gamle>=tall::SANK_MINST) { v[Baer]=d; break; }
		}
	return m;
}

int main(int argc, char** argv)
{
	int n=500;
	if (argc>2) return 2;
	if (argc==2)
	{
		std::string_view s=argv[1]; auto r=std::from_chars(s.data(),s.data()+s.size(),n);
		if (r.ec!=std::errc{} || r.ptr!=s.data()+s.size() || n<1) return 2;
	}
	std::vector<Kartmaal> kart;
	for (int i=0; i<n; ++i) kart.push_back(Maal(i+1));
	std::cout << n << " kart, hus innen " << RADIUS << " ruter. -1 betyr mangler.\nMål min p10 p50 p90 maks mangler\n";
	const auto vis=[](int v){return v==MANGLER ? -1 : v;};
	for (int j=0; j<Antall; ++j)
	{
		std::vector<int> a;
		for (const auto& m : kart) a.push_back(m.verdi[j]);
		std::sort(a.begin(),a.end());
		std::cout << navn[j];
		for (int p : {0,10,50,90,100}) std::cout << " " << vis(a[(a.size()-1)*p/100]);
		std::cout << " " << std::count(a.begin(),a.end(),j==Hus ? 0 : MANGLER) << "\n";
		// Hvert mål teller likt. Tell hvor mange kart som er strengt bedre.
		for (auto& m : kart)
			m.sum+=j==Hus ? a.end()-std::upper_bound(a.begin(),a.end(),m.verdi[j]) :
				std::lower_bound(a.begin(),a.end(),m.verdi[j])-a.begin();
	}
	std::stable_sort(kart.begin(),kart.end(),[](const auto& a,const auto& b){return a.sum>b.sum;});
	std::cout << "Frø vann stein bær skog hustomter\n";
	for (int i=0; i<std::min(n,10); ++i)
	{
		std::cout << kart[i].fro;
		for (int v : kart[i].verdi) std::cout << " " << vis(v);
		std::cout << "\n";
	}
}
