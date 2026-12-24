// Bygg med Kjerne/*.cpp. Argumentet er antall frø fra 1, tiårstallene gjelder alle kart til sammen.
#include "../Source/Gardsspill/Kjerne/Nabo.h"
#include <algorithm>
#include <charconv>
#include <iostream>
#include <numeric>
#include <string_view>
using namespace gard;
using namespace gard::nabo;

struct Tiaar
{
	long long vokst=0, krympet=0, lik=0, borte=0, nye=0, angrep=0;
	int folk=0, hus=0, varer=0, flokker=0;
};

int main(int argc, char** argv)
{
	int n=100;
	if (argc>2) return 2;
	if (argc==2)
	{
		std::string_view s=argv[1]; auto r=std::from_chars(s.data(),s.data()+s.size(),n);
		if (r.ec!=std::errc{} || r.ptr!=s.data()+s.size() || n<1) return 2;
	}
	Tiaar tallene[5];
	int flest=-1, fro=0, aar=0, by=0, hardt=-1, utsatt=0;
	for (int i=0; i<n; ++i)
	{
		const auto k=LagKart(i+1);
		// Fast bygd som i nabo_test. Vi betaler aldri krav og lar Nabo avgjøre kampene.
		Bygda vi; vi.x=k.sx; vi.y=k.sy; vi.folk=18; vi.voksne=12; vi.vakter=2;
		vi.lager[Mat]=400; vi.lager[Ved]=300; vi.lager[Stein]=60;
		auto v=NyeByer(k,i+1,vi);
		int angrep=0;
		for (auto& t : tallene)
		{
			std::vector<int> start;
			for (const auto& b : v.byer) start.push_back(b.lever ? b.Folk() : -1);
			for (int d=0; d<10*AAR; ++d)
			{
				std::vector<bool> levde;
				for (const auto& b : v.byer) levde.push_back(b.lever);
				++vi.dag; vi.tid=vi.dag/tall::AARSDAGER%4;
				for (const auto& e : NyMorgen(v,vi)) if (e.slag==Nyhet::Angrepet) { ++t.angrep; ++angrep; }
				t.flokker=std::max(t.flokker,int(v.flokker.size()));
				for (size_t j=0; j<v.byer.size(); ++j)
				{
					const auto& b=v.byer[j];
					if (levde[j] && !b.lever) { ++t.borte; start[j]=-1; }
					if (!levde[j] && b.lever) ++t.nye;
					if (!b.lever) continue;
					t.folk=std::max(t.folk,b.Folk()); t.hus=std::max(t.hus,b.hus);
					t.varer=std::max(t.varer,std::accumulate(b.lager,b.lager+GODS,0));
					if (b.Folk()>flest) { flest=b.Folk(); fro=i+1; aar=(vi.dag-1)/AAR+1; by=int(j); }
				}
			}
			// Sammenlign bare byer som var bebodd gjennom hele tiåret.
			for (size_t j=0; j<start.size(); ++j) if (start[j]>=0)
			{
				const int endring=v.byer[j].Folk()-start[j];
				if (endring>0) ++t.vokst; else if (endring<0) ++t.krympet; else ++t.lik;
			}
		}
		if (angrep>hardt) { hardt=angrep; utsatt=i+1; }
	}
	std::cout << n << " kart. De fire siste kolonnene er høyeste dagstall for én by eller flokker på ett kart.\n"
		<< "År vokst krympet lik forlatt grunnlagt angrep folk hus varer flokker\n";
	int slutt=0;
	for (const auto& t : tallene)
	{
		slutt+=10;
		std::cout << slutt << ' ' << t.vokst << ' ' << t.krympet << ' ' << t.lik << ' ' << t.borte << ' ' << t.nye << ' '
			<< t.angrep << ' ' << t.folk << ' ' << t.hus << ' ' << t.varer << ' ' << t.flokker << '\n';
	}
	std::cout << "Størst: frø " << fro << " by " << by << " år " << aar << " med " << flest
		<< " hjemme. Flest angrep: frø " << utsatt << " med " << hardt << "\n";
}
