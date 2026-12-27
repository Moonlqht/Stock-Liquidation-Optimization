// Runs every strategy in many random markets and writes one row per market to markets.csv.
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "baselines.cpp"
#include "solver.cpp"

int main(){
    const long double shares = 100000, price = 100, lambda = 2e-7;
    const int N = 13, T = 5, MARKETS = 300;
    const std::vector<std::string> names = {"TWAP", "VWAP", "Linear AC", "Optimized"};

    std::mt19937_64 rng(7);
    std::uniform_real_distribution<double> randomSigma(0.5, 4);                              // daily $ volatility
    std::uniform_real_distribution<double> randomLogVolume(std::log(3e5), std::log(5e6));    // shares per day
    std::uniform_real_distribution<double> randomOpening(0.13, 0.15);                        // share of volume in first 30 min

    std::ofstream out("markets.csv");
    out << std::fixed << std::setprecision(4) << "seed,sigma,dailyVolume,opening,priceMove";
    for(auto &name : names) out << ',' << name << " score," << name << " shortfall";
    out << '\n';

    for(int seed = 1; seed <= MARKETS; seed++){
        const long double sigma = randomSigma(rng), volume = std::exp(randomLogVolume(rng)), opening = randomOpening(rng);
        market mkt(price, sigma, N, T, volume, seed, opening);
        impact imp(1e-6, sigma, 0.5, N);
        baseline base(shares, N, T, mkt, imp);
        solver opt(shares, N, T, mkt, imp);

        out << seed << ',' << sigma << ',' << volume << ',' << opening << ',' << mkt.getFinalPrice() - price;
        // score = impact cost + lambda * variance (planned); shortfall = starting value - simulated proceeds (realized)
        auto report = [&](long double proceeds, const std::vector<long double> &path){
            auto [c, v] = opt.costAndVariance(path);
            out << ',' << c + lambda * v << ',' << shares * price - proceeds;
        };
        long double proceeds = base.twap();
        report(proceeds, base.path);
        proceeds = base.vwap();
        report(proceeds, base.path);
        proceeds = base.baseAC(lambda);
        report(proceeds, base.path);
        proceeds = opt.solve(lambda);
        report(proceeds, opt.path);
        out << '\n';
    }
    std::cout << "Wrote " << MARKETS << " markets to markets.csv\n";
}
