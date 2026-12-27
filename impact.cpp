#pragma once
#include <cassert>
#include <cmath>
#include <utility>

class impact{
    private:
        long double gamma; //Permanent impact parameter for permanent impact function. Higher = more risky
        long double sigma; //Daily volatility parameter for temporary impact function. Higher = more volatile
        long double eta; //Liquidity parameter for temporary impact function. Higher = more temporary impact
        int N; //The number of time steps in a day. Tau can be calculated by 1/N. 
        long double timeStep; //Size of each time step (1/N), calculated in days (tau)

    public:
        impact(long double _gamma, long double _sigma, long double _eta, int _N){
            gamma = _gamma;
            sigma = _sigma;
            eta = _eta;
            N = _N;

            timeStep = 1.0 / N;
        }

        //Function that can be called from the outside. Returns {permanent impact, temporary impact}, after selling n stocks. The current state should be totalBinVolume as stocks sold regularly, x for total stocks on hand from us, and n stocks sold.
        std::pair<long double, long double> sellShares(long double totalBinVolume, long double x, long double n){
            assert((n >= 0 && n <= x) && "Trying to sell more stocks than what is on hand");
            std::pair<long double, long double> ans = {permanentImpact(x, n), temporaryImpact(totalBinVolume, n)};
            return ans;
        }

        long double getGamma(){
            return gamma;
        }

        long double getSigma(){
            return sigma;
        }

        long double getEta(){
            return eta;
        }
        
    private:
        //This function calculates the permanent impact of selling n shares. Note that we're assuming that the current stocks on hand are sold as a gradient, not all at once, hence (x-n/2). 
        long double permanentImpact(long double x, long double n){
            //Calculates midpoint of stocks sold and the permanent impact caused by that. Note that this is equivalent to affecting all remaining stocks and half the current ones. 
            return (gamma * n * (x-n/2.0));
        }

        //This function calculates the temporary impact of selling n shares. Note that we're assuming that the current transaction ONLY affects the current transaction. Nothing else. 
        long double temporaryImpact(long double totalBinVolume, long double n){
            return n * eta * sigma * std::sqrt(n / totalBinVolume);
        }
};