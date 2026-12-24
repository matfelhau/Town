#pragma once
#include <charconv>
#include <iostream>
#include <limits>
#include <string_view>

// Uten argumenter beholdes prøvens eget utvalg.
struct Provefro
{
	int forste=1, antall=0;
	bool Les(int argc, char** argv)
	{
		if (argc==1) return true;
		const auto tall=[](std::string_view s, int& n) {
			const auto slutt=s.data()+s.size();
			auto r=std::from_chars(s.data(),slutt,n);
			return r.ec==std::errc{} && r.ptr==slutt && n>=0;
		};
		if (argc==3 && tall(argv[1],forste) && tall(argv[2],antall) && antall>0 &&
			antall-1<=std::numeric_limits<int>::max()-forste) return true;
		std::cerr << "Bruk: " << argv[0] << " [første_frø antall]\n";
		return false;
	}
};
