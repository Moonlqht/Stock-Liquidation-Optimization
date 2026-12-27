#pragma once
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>
#include "market.cpp"
#include "impact.cpp"

class solver{
    private:
        long double S0; // Initial number of stocks to sell
        int N; // Number of time steps to simulate the stock price evolution, per day
        int T; // The number of days allotted to sell all the stocks
        market &mkt; // Reference to the market that we're simulating the program with
        impact &imp; // Reference to the impact that we're simulating the program with

        // This function calculates the cost of selling stocks in a specific time step. It uses the parameters from the impact model (sigma and eta) and the volume of stocks traded in that time step to determine the cost associated with selling stocks.
        long double cost(int step){
            return (imp.getSigma() * imp.getEta() / sqrt(mkt.getVolumeInStep(step)));
        }

        // This function calculates the risk associated with holding stocks in a specific time step. It uses the parameters from the impact model (sigma) and the volume of stocks traded in that time step to determine the risk associated with holding stocks.
        long double risk(int step){
            return (imp.getSigma() * imp.getSigma() * mkt.getVolumeInStep(step) / mkt.getDailyVolume());
        }

    public:
        std::vector<long double> path; // optimized holdings

        // Expected temporary impact cost and variance of any schedule, for comparing strategies without price noise.
        std::pair<long double, long double> costAndVariance(const std::vector<long double> &h){
            long double c = 0, v = 0;
            for(int step = 0;step + 1 < (int)h.size();step++){
                long double n = std::max(0.0L, h[step] - h[step + 1]);
                c += cost(step % N) * n * sqrt(n);
                v += risk(step % N) * h[step] * h[step];
            }
            return {c, v};
        }

        solver(long double _S0, long double _N, long double _T, market &_mkt, impact &_imp):mkt(_mkt), imp(_imp){
            S0 = _S0;
            N = _N;
            T = _T;
        }

        // This function implements the optimization algorithm to find the optimal selling strategy that maximizes the total profit from selling all stocks over the specified time period. It uses dynamic programming (backward induction) over the number of stocks still held, while ensuring that the total number of stocks sold does not exceed the initial number of stocks (S0). The final profit is calculated by simulating the selling process using the optimized holdings and accounting for market prices and impact costs.
        long double solve(long double lambda){
            mkt.reset();

            // Dynamic programming over shares remaining, on a grid of GRID equal lots.
            // value[i] = lowest (impact cost + lambda * variance) from this step on, holding i lots.
            const int GRID = 2000;
            const int steps = N * T;
            const long double lot = S0 / GRID;

            std::vector<long double> tradeCost(GRID + 1);
            for(int j = 0;j <= GRID;j++){
                tradeCost[j] = j * lot * sqrt(j * lot);
            }

            std::vector<long double> value(GRID + 1, INFINITY);
            value[0] = 0; // must end with nothing left
            std::vector<std::vector<int>> sell(steps, std::vector<int>(GRID + 1, 0));

            for(int step = steps - 1;step >= 0;step--){
                const long double c = cost(step % N), r = lambda * risk(step % N);
                std::vector<long double> current(GRID + 1, INFINITY);
                for(int i = 0;i <= GRID;i++){
                    const long double holdingRisk = r * (i * lot) * (i * lot);
                    for(int j = 0;j <= i;j++){
                        long double total = c * tradeCost[j] + holdingRisk + value[i - j];
                        if(total < current[i]){
                            current[i] = total;
                            sell[step][i] = j;
                        }
                    }
                }
                value = current;
            }

            // Follow the best trades forward from the full position.
            std::vector<long double> holdings;
            int left = GRID;
            for(int step = 0;step < steps;step++){
                holdings.push_back(left * lot);
                left -= sell[step][left];
            }
            holdings.push_back(left * lot);

            path = holdings;
            long double ans = 0;

            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
                    int overallStep = day * N + step;
                    long double sellInPeriod = holdings[overallStep] - holdings[overallStep+1];
                    ans += mkt.nextPrice() * sellInPeriod;
                    std::pair<long double, long double> i;
                    if(day == T-1 && step == N-1){
                        i = imp.sellShares(mkt.getVolumeInStep(step), holdings[overallStep], holdings[overallStep]);
                    }else{
                        i = imp.sellShares(mkt.getVolumeInStep(step), holdings[overallStep], std::min(sellInPeriod, holdings[overallStep]));
                    }
                    ans -= i.first + i.second;
                }
            }

            return ans;
        }
};