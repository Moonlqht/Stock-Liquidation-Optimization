#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include "baselines.cpp"
#include "solver.cpp"

int main(){
    const long double shares = 100000, lambda = 2e-7;
    const int N = 13, T = 5; // 30-minute bins, 5 days

    market mkt(100, 2, N, T, 1000000, 42, 0.14); // price, daily $ vol, N, T, daily volume, seed, opening proportion
    impact imp(1e-6, 2, 0.5, N);                 // gamma, sigma, eta, N
    baseline base(shares, N, T, mkt, imp);
    solver opt(shares, N, T, mkt, imp);

    base.twap();
    auto twap = base.path;
    base.vwap();
    auto vwap = base.path;
    base.baseAC(lambda);
    auto ac = base.path;
    opt.solve(lambda);
    auto best = opt.path;

    std::cout << std::fixed << std::setprecision(0);
    std::cout << "Strategy    ImpactCost($)  RiskStdDev($)  Cost+lambda*Var (lower is better)\n";
    auto report = [&](const std::string &name, const std::vector<long double> &h){
        auto [c, v] = opt.costAndVariance(h);
        std::cout << std::left << std::setw(12) << name << std::setw(15) << c << std::setw(15) << std::sqrt(v) << c + lambda * v << "\n";
    };
    report("TWAP", twap);
    report("VWAP", vwap);
    report("Linear AC", ac);
    report("Optimized", best);

    std::ofstream out("schedules.csv");
    out << "step,TWAP,VWAP,Linear AC,Optimized\n";
    for(int i = 0; i <= N * T; i++)
        out << i << ',' << twap[i] << ',' << vwap[i] << ',' << ac[i] << ',' << best[i] << '\n';
}
