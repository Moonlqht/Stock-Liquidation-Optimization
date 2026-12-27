#pragma once
#include <vector>
#include <iostream>
#include <random>
#include <algorithm>
#include <cassert>
#include <ctime>
#include <cmath>
#include <stdexcept>

class market{
    private:
        const long double SESSION_START = 9.5; //Start of trading session in hours (9:30)
        const long double SESSION_END = 16; //End of trading session in hours (16:00)
        const long double HOURS_IN_A_DAY = SESSION_END - SESSION_START; //Number of hours in a trading day (9:30 to 16:00)
        const long double VERTEX = 12.5; //Vertex of the volume distribution function, in hours (12:30). NOT THE MIDPOINT OF THE TIME FRAME. 

        long double S0; //Initial stock price
        long double sigma; //DAILY volatility of the stock price (in dollars)
        int T; //Time to sell all stocks (maturity), calculated in days
        long double totalVolume; //Total volume of stocks constantly in circulation per day
        int N; //Number of time steps to simulate the stock price evolution, per day
        int totalSteps; //Total number of time steps to simulate the stock price evolution, calculated as N*T
        unsigned long long seed; //Random seed for generating stock prices
        std::mt19937_64 rng; //Random number generator for generating stock prices
        std::normal_distribution<long double> stdNormal; //Standard normal distribution for generating stock prices
        std::vector<std::vector<long double>> prices; //Vector to store stock prices at each time step
        long double timeStep; //Size of each time step (1/N), calculated in days (tau)
        long double finalPrice; //The final price of the stock

        long double a, b; //Coefficients for the volume distribution function. f(x) = a(x-12.5)^2 + b, where x is the time in hours (9.5 to 16)
        int curStep, curDay; //Current time step and current day in the simulation

    public:
        market(long double _S0, long double _sigma, int _N, int _T, long double _totalVolume, unsigned long long _seed, long double openingProportion){
            S0 = _S0;
            sigma = _sigma;
            N = _N;
            T = _T;
            totalVolume = _totalVolume;
            seed = _seed;

            rng.seed(seed);
            stdNormal = std::normal_distribution<long double>(0.0, 1.0);
            timeStep = 1.0 / N;
            totalSteps = N * T;
            curStep = 0;
            curDay = 0;

            generateVolume(openingProportion);
            generatePrices();
        };
    
    private: 
        // This function generates stock prices for the entire simulation period (T days) based on the initial stock price (S0), volatility (sigma), and the volume distribution function. The generated prices are stored in a 2D vector, where each row represents a day and each column represents a time step within that day.
        void generatePrices(){
            prices.clear();
            prices = std::vector<std::vector<long double>>(T, std::vector<long double>(N));
            long double pre = S0;
            std::vector<long double> sigma_k(N);
            // Precomputes the volatility for each step based on the volume distribution function. This is done to avoid recalculating the volatility for each time step, which would be inefficient.
            for(int step = 0;step < N;step++){
                long double volume = volumeBetween(clockHour(step), clockHour(step+1));
                sigma_k[step] = sigma * std::sqrt(volume / (totalVolume/N));
            }

            for(int day = 0;day < T;day++){
                for(int step = 0;step < N;step++){
                    // Volatility for each step = Overall volatility * sqrt(volume traded in this step / average volume traded in a step), then again multiplied by sqrt(timeStep) to account for the time step size (cancelling N out). This is based on the assumption that volatility is proportional to the square root of time and volume.
                    // This is because variance is proportional to time and volume, and volatility is the square root of variance.
                    long double val = stdNormal(rng) *  sigma_k[step] * std::sqrt(timeStep);
                    prices[day][step] = pre;
                    pre += val;
                }
            }

            finalPrice = pre;
        }

        // IMPORTANT: openingProportion SHOULD BE BETWEEN 0.12 and 0.16. OTHERWISE, THE VOLUME DISTRIBUTION FUNCTION WILL NOT LOOK GREAT. ALSO, TRY AVOIDING VALUES CLOSE TO 0.12 AND 0.16. IDEALLY BETWEEN 0.13 AND 0.15.
        // THE HARD BOUNDARIES FOR openingProportion ARE 1/13 AND 68.25/419.25. BEYOND THIS RANGE, THE FUNCTION WILL NOT RUN.
        // Source: "Intraday Trading Volume Patterns of Equity Markets: A Study of US and European Stock Markets" (https://www.researchgate.net/publication/242770982_Intra-day_Trading_Volume_Patterns_Of_Equity_Markets_A_Study_Of_US_And_European_Stock_Markets)
        void generateVolume(long double openingProportion){ //openingProportion is the proportion of total volume traded between 09:30 to 10:00
            if(openingProportion <= 1/13.0 || openingProportion >= 68.25/419.25){
                throw std::invalid_argument("openingProportion out of range");
            }
            // f(x) = a(x-12.5)^2 + b
            // F(x) = (a/3)(x-12.5)^3 + bx + C

            // totalVolume = F(16) - F(9.5) = (a/3)(16-12.5)^3 + 16b - ((a/3)(9.5-12.5)^3 + 9.5b) = (69.875/3)a + 6.5b = 1
            // b = 1/6.5 - (10.75/3)a

            // F(10) - F(9.5) = 0.5b + (-15.625/3)a + 9a = 0.5b + (11.375/3)a = openingProportion
            // (22.75/3)a + b = 2 * openingProportion
            // 4a + 1/6.5     = 2 * openingProportion
            // a              = openingProportion/2 - 1/26

            // b              = 1/6.5 - (10.75/3)(openingProportion/2 - 1/26)
            // b              = 22.75/78 - 5.375/3 * openingProportion

            a = openingProportion/2 - 1/26.0;
            b = 22.75/78 - 5.375/3 * openingProportion;

            a *= totalVolume;
            b *= totalVolume;
        }

        long double volumeBetween(long double t1, long double t2){ //t1 and t2 are in hours (9.5 to 16), the time range for which we want to calculate the volume of stocks traded
            assert(t1 >= SESSION_START && t1 <= SESSION_END && t2 >= SESSION_START && t2 <= SESSION_END && t1 < t2 && "Error: t1 or t2 are out of bounds.");
            return (a/3.0) * ((t2 - VERTEX)*(t2 - VERTEX)*(t2 - VERTEX) - (t1 - VERTEX)*(t1 - VERTEX)*(t1 - VERTEX)) + b * (t2 - t1);
        }

        long double clockHour(int stepNumber){ //stepNumber is the number of time steps since the start of the trading session ON THIS CURRENT DAY
            assert (stepNumber >= 0 && stepNumber <= N && "Error: stepNumber is out of bounds.");
            return SESSION_START + (stepNumber * timeStep * HOURS_IN_A_DAY);
        }
    
    public:
        // This function returns the next stock price in the simulation. It keeps track of the current day and current time step, and returns the corresponding price from the prices vector. If the simulation has ended (i.e., all days have been simulated), it returns std::nullopt to indicate that there are no more prices to return.
        long double nextPrice(){
            if(curStep == N){
                curStep = 0;
                curDay++;
            }
            if(curDay >= T){
                throw std::invalid_argument("Day out of range");
            }
            return prices[curDay][curStep++];
        }

        // This function returns the volume of stocks traded in a specific time step. It calculates the volume by calling the volumeBetween function with the start and end times of the specified time step. The start time is calculated using the clockHour function, and the end time is calculated by adding one to the step number (to get the next time step).
        long double getVolumeInStep(int stepNumber){ //stepNumber is the number of time steps since the start of the trading session ON THIS CURRENT DAY
            if(stepNumber < 0 || stepNumber >= N){
                throw std::invalid_argument("stepNumber out of range");
            }
            return volumeBetween(clockHour(stepNumber), clockHour(stepNumber+1));
        }

        void reset(){
            curStep = 0;
            curDay = 0;
        }

        long double getDailyVolume(){
            return totalVolume;
        }

        long double getFinalPrice(){
            return finalPrice;
        }
};