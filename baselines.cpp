#pragma once
#include <utility>
#include <vector>
#include "market.cpp"
#include "impact.cpp"

class baseline{
        long double S0; //The number of stocks to sell
        int N; //Number of time steps to simulate the stock price evolution, per day
        int T; //The number of days allotted to sell all the stocks
        market& mkt; //The market that we're simulating the program with
        impact& imp; //The impact that we're simulating the program with

    public:
        std::vector<long double> path; // shares held before each step, then at the end

        baseline(long double _S0, int _N, int _T, market& _mkt, impact& _imp): mkt(_mkt), imp(_imp){
            S0 = _S0;
            N = _N;
            T = _T;
        }

        // This function calculates the total profit of selling all stocks using the TWAP (Time-Weighted Average Price) strategy. It iterates through each day and each time step, calculating the amount of stocks to sell in each period based on the total number of stocks and the number of days and time steps. It then calculates the revenue from selling those stocks at the current market price, subtracts the permanent and temporary impact costs, and updates the remaining stocks to sell.
        long double twap(){
            mkt.reset();
            path.clear();
            long double ans = 0;
            long double X = S0;
            long double sellPerPeriod = X / T / N;
            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
                    path.push_back(X);
                    ans += mkt.nextPrice() * sellPerPeriod;
                    std::pair<long double, long double> i;
                    if(day == T-1 && step == N-1){
                        i = imp.sellShares(mkt.getVolumeInStep(step), X, X);
                    }else{
                        i = imp.sellShares(mkt.getVolumeInStep(step), X, std::min(sellPerPeriod, X));
                    }
                    ans -= i.first + i.second;
                    X -= sellPerPeriod;
                }
            }
            path.push_back(X);
            return ans;
        }

        // This function calculates the total profit of selling all stocks using the VWAP (Volume-Weighted Average Price) strategy. It iterates through each day and each time step, calculating the amount of stocks to sell in each period based on the total number of stocks and the number of days. It then calculates the revenue from selling those stocks at the current market price, subtracts the permanent and temporary impact costs, and updates the remaining stocks to sell.
        long double vwap(){
            mkt.reset();
            path.clear();
            long double ans = 0;
            long double X = S0;
            long double sellPerDay = X / T;
            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
                    path.push_back(X);
                    long double sellInPeriod = sellPerDay / mkt.getDailyVolume() * mkt.getVolumeInStep(step);
                    ans += mkt.nextPrice() * sellInPeriod;
                    std::pair<long double, long double> i;
                    if(day == T-1 && step == N-1){
                        i = imp.sellShares(mkt.getVolumeInStep(step), X, X);
                    }else{
                        i = imp.sellShares(mkt.getVolumeInStep(step), X, std::min(sellInPeriod, X));
                    }
                    
                    ans -= i.first + i.second;
                    X -= sellInPeriod;
                }
            }

            path.push_back(X);
            return ans;
        }

        // This function calculates the total profit of selling all stocks using the Almgren-Chriss optimal execution strategy. It iterates through each day and each time step, calculating the amount of stocks to sell in each period based on the Almgren-Chriss model. It then calculates the revenue from selling those stocks at the current market price, subtracts the permanent and temporary impact costs, and updates the remaining stocks to sell.
        long double baseAC(long double lambda){
            mkt.reset();
            path.clear();
            long double ans = 0;
            long double X = S0;
            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
                    path.push_back(X);
                    auto [nday, nstep] = nextTime(day, step);
                    long double sellInPeriod = holdings(day, step, lambda) - holdings(nday, nstep, lambda);
                    ans += mkt.nextPrice() * (sellInPeriod);
                    std::pair<long double, long double> i;
                    if(day == T-1 && step == N-1){
                        i = imp.sellShares(mkt.getVolumeInStep(step), X, X);
                    }else{
                        i = imp.sellShares(mkt.getVolumeInStep(step), X, std::min(sellInPeriod, X));
                    }
                    ans -= i.first + i.second;
                    X -= sellInPeriod;
                }
            }
            path.push_back(X);
            return ans;
        }

    private:
        // Helper function to calculate the number of stocks to hold at a given time step based on the Almgren-Chriss model. It uses the hyperbolic sine function to determine the optimal holdings based on the remaining time and the parameters of the impact model.
        long double holdings(int day, int step, long double lambda){
            long double tau = 1.0L / N;
            long double t_k = day + step * tau;
            // Linear AC needs a linear impact coefficient, so match it to the square-root impact at the TWAP slice size.
            long double slice = S0 / (N * T);
            long double binVolume = mkt.getDailyVolume() / N;
            long double etaLinear = imp.getEta() * imp.getSigma() * tau / sqrt(slice * binVolume);
            long double etaTilde = etaLinear - 0.5 * imp.getGamma() * tau;
            if(lambda <= 0) return S0 * (T - t_k) / T;
            long double kappa = acosh(1 + lambda * imp.getSigma() * imp.getSigma() * tau * tau / (2 * etaTilde)) / tau; // per day
            return S0 * sinh(kappa * (T - t_k)) / sinh(kappa * T);
        }

        // Helper function to determine the next time step in the simulation. It increments the current time step, and if it reaches the end of the day (N), it resets to 0 and increments the day. It returns a pair containing the updated day and time step.
        std::pair<int, int> nextTime(int day, int time){
            time++;
            if(time == N){
                time = 0;
                day++;
            }
            return {day, time};
        }
};