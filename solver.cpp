#include <market.cpp>
#include <impact.cpp>

class solver{
    private:
        long double S0;
        int N;
        int T;
        market &mkt;
        impact &imp;

        long double cost(int step){
            return (imp.getSigma() * imp.getEta() / sqrt(mkt.getVolumeInStep(step)));
        }

        long double risk(int step){
            return (imp.getSigma() * imp.getSigma() * mkt.getVolumeInStep(step) / mkt.getDailyVolume());
        }

        std::vector<long double> gradient(const std::vector<long double> &holdings, long double lambda){
            std::vector<long double> ans;
            ans.push_back(0);

            for(int step = 1;step < holdings.size() - 1;step++){
                ans.push_back(1.5 * (cost(step % N) * sqrt(holdings[step] - holdings[step + 1]) - cost((step+N-1) % N) * sqrt(holdings[step - 1] - holdings[step])) + (2 * lambda * risk(step % N) * holdings[step]));
            }
            ans.push_back(0);
            return ans;
        }

        long double objective(const std::vector<long double> &holdings, long double lambda){
            long double ans = 0;
            for(int step = 0;step < holdings.size() - 1;step++){
                ans += cost(step % N) * (holdings[step] - holdings[step + 1]) * sqrt(holdings[step] - holdings[step + 1]) + lambda * risk(step % N) * holdings[step] * holdings[step];
            }

            return ans;
        }

    public:
        solver(long double _S0, long double _N, long double _T, market &_mkt, impact &_imp):mkt(_mkt), imp(_imp){
            S0 = _S0;
            N = _N;
            T = _T;
        }

        long double solve(long double lambda){
            mkt.reset();

            //c_k = eta * sigma / sqrt(V_k)
            //r_k = sigma^2 V_k / V_daily

            const int iterations1 = 100;
            const int iterations2 = 25;

            std::vector<long double> holdings;
            long double pre = S0;
            long double sellPerDay = S0 / T;
            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
                    long double sellInPeriod = sellPerDay / mkt.getDailyVolume() * mkt.getVolumeInStep(step);
                    holdings.push_back(pre);
                    pre -= std::min(sellInPeriod, pre);
                }
            }

            holdings.push_back(pre);

            for(int _ = 0;_ < iterations1;_++){
                std::vector<long double> adjust = gradient(holdings, lambda);
                adjust[0] = 0;
                adjust[adjust.size()-1] = 0;
                long double length = 0;
                for(auto i:adjust){
                    length += i * i;
                }

                if(length == 0){
                    goto computeFinalAns;
                }
                length = sqrt(length);

                long double left = 0;
                long double right = N * T;

                for(int i = 1;i < adjust.size();i++){
                    adjust[i] /= length;
                    if(adjust[i-1] > adjust[i]){
                        right = std::min(right, (holdings[i-1] - holdings[i]) / (adjust[i-1] - adjust[i]));
                    }
                }

                for(int _ = 0;_ < iterations2;_++){
                    long double midLeft = left + (right - left)/3;
                    long double midRight = right - (right - left)/3;

                    std::vector<long double> vecLeft = holdings;
                    std::vector<long double> vecRight = holdings;
                    for(int i = 1;i < N * T;i++){
                        vecLeft[i] -= adjust[i] * midLeft;
                        vecRight[i] -= adjust[i] * midRight;
                    }

                    long double ansLeft = objective(vecLeft, lambda);
                    long double ansRight = objective(vecRight, lambda);

                    if(ansLeft < ansRight){
                        right = midRight;
                    }else{
                        left = midLeft;
                    }
                }

                long double mid = (left + right)/2;
                for(int i = 1;i < N * T;i++){
                    holdings[i] -= adjust[i] * mid;
                }
            }

            computeFinalAns:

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