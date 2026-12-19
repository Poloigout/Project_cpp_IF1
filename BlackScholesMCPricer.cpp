#include "BlackScholesMCPricer.h"
#include "AsianOption.h"
#include "MT.h"
#include <cmath>
#include <stdexcept>

BlackScholesMCPricer::BlackScholesMCPricer(Option* _option, double price,
    double interest, double vol)
    : NbPaths(0), option(_option), asset_price(price),
    interest_rate(interest), volatility(vol),
    sumPayoff(0.0), sumPayoffSq(0.0) {
}

int BlackScholesMCPricer::getNbPaths() const {
    return NbPaths;
}

void BlackScholesMCPricer::generate(int nb_paths) {
    double T = option->getExpiry();                  // pour une asiatique : t_m
    double disc = std::exp(-interest_rate * T);
    double mu = interest_rate - 0.5 * volatility * volatility;

    std::vector<double> times;
    if (option->isAsianOption())
        times = static_cast<AsianOption*>(option)->getTimeSteps();
    else
        times = { T };                               // européenne : m = 1

    std::vector<double> path(times.size());          // tampon local, rien n'est stocké dans l'objet

    for (int i = 0; i < nb_paths; ++i) {
        double S = asset_price;
        double tPrev = 0.0;
        for (size_t k = 0; k < times.size(); ++k) {
            double dt = times[k] - tPrev;
            S *= std::exp(mu * dt + volatility * std::sqrt(dt) * MT::rand_norm());
            path[k] = S;
            tPrev = times[k];
        }
        double x = disc * option->payoffPath(path);
        sumPayoff += x;
        sumPayoffSq += x * x;
        ++NbPaths;
    }
}

double BlackScholesMCPricer::operator()() const {
    if (NbPaths == 0)
        throw std::runtime_error("Estimation indefinie : aucun chemin genere");
    return sumPayoff / NbPaths;
}

std::vector<double> BlackScholesMCPricer::confidenceInterval() const {
    if (NbPaths < 2)
        throw std::runtime_error("Pas assez de chemins pour l'intervalle de confiance");
    double mean = sumPayoff / NbPaths;
    double var = (sumPayoffSq - NbPaths * mean * mean) / (NbPaths - 1);
    if (var < 0.0) var = 0.0;                        // protection contre l'arrondi
    double half = 1.96 * std::sqrt(var / NbPaths);
    return { mean - half, mean + half };
}