#include <market.cpp>
#include <impact.cpp>

class baseline{
    private:
        long double S0; //The number of stocks to sell
        int N; //Number of time steps to simulate the stock price evolution, per day
        int T; //The number of days allotted to sell all the stocks
        market& mkt; //The market that we're simulating the program with
        impact& imp; //The impact that we're simulating the program with

    public:
        baseline(long double _S0, int _N, int _T, market& _mkt, impact& _imp): mkt(_mkt), imp(_imp){
            S0 = _S0;
            N = _N;
            T = _T;
        }

        long double twap(){
            mkt.reset();
            long double ans = 0;
            long double X = S0;
            long double sellPerPeriod = X / T / N;
            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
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
            return ans;
        }

        long double vwap(){
            mkt.reset();
            long double ans = 0;
            long double X = S0;
            long double sellPerDay = X / T;
            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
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

            return ans;
        }

        long double baseAC(long double lambda){
            mkt.reset();
            long double ans = 0;
            long double X = S0;
            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
                    auto [nday, nstep] = nextTime(day, step);
                    long double sellInPeriod = holdings(nday, nstep, lambda) - holdings(day, step, lambda);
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
            return ans;
        }

    private:
        long double holdings(int day, int step, long double lambda){
            long double t_k = day + step * 1.0 / N;
            long double etaTilde = imp.getEta() - 0.5 * imp.getGamma() / N;
            long double kappa = acosh(1 + (lambda * imp.getSigma() * imp.getSigma() / N / N) / (2 * etaTilde * N));
            return S0 * sinh(kappa * (T - t_k)) / sinh(kappa * T);
        }

        std::pair<int, int> nextTime(int day, int time){
            time++;
            if(time == N){
                time = 0;
                day++;
            }
            return {day, time};
        }
};