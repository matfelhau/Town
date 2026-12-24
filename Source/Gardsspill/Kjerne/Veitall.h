#pragma once
#include <chrono>
// Bare for måling. Flettes ikke
struct Veitall { long long mange = 0, naer = 0, rotnei = 0, direkte = 0, langs = 0, nLangs = 0, rot = 0, innover = 0, nVandre = 0, nMange = 0; int nOpp = 0, nOmr = 0, nRot = 0, slag = 0; double msOpp = 0, msOmr = 0, msRot = 0, msLangs = 0, msUt = 0, msInn = 0; };
inline Veitall vt;
struct Veitid { double& m; std::chrono::steady_clock::time_point a = std::chrono::steady_clock::now(); explicit Veitid(double& x) : m(x) {} ~Veitid() { m += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - a).count(); } };
struct Jobbtall { long long n = 0, tomme = 0, ruter = 0, ruterTomme = 0, finnes = 0, bare = 0, faa = 0; double ms = 0; };
inline Jobbtall jt[32]; inline long long andre[5]; inline double andreMs[5];
