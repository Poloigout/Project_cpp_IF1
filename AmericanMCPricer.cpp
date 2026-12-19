
#include <iostream>
#include "Option.h"
#include "AmericanMCPricer.h"
#include <stdexcept>

#include "MT.h"
#include<cmath>
#include<algorithm>




AmericanMCPricer::AmericanMCPricer(Option* option,double S0, double r, double sigma, int nbSteps) 
	: _option(option), _S0(S0), _r(r), _sigma(sigma), _m(nbSteps)

{
	if (nbSteps < 1)
		throw std::invalid_argument("AmericanMCPricer: nbSteps must be >=1");
}


// renvoie H(S, k), la valeur de l'option au prix S et à la date t_k
double AmericanMCPricer::randomTreeNode(double S, int k, int nbBranches) const {
    double intrinsic = _option->payoff(S) ;       //payoff au pri               // h(S) : valeur si on exerce maintenant

    // Cas de base : à l'échéance, on ne peut plus attendre
    if (k == _m)
        return intrinsic ;

    // Appel récursif : on tire b successeurs et on fait la moyenne de leurs valeurs
    double dt = _option->getExpiry() / _m;
    double sum = 0.0;
    for (int j = 0; j < nbBranches; ++j) {


        double Sj =S*exp((_r -(0.5)*_sigma*_sigma)*dt + _sigma*sqrt(dt)*MT::rand_norm()) ;                         // S · exp((r − σ²/2)·dt + σ·√dt·Z), avec Z = MT::rand_norm()
        
        sum += randomTreeNode(Sj , k+1 , nbBranches);
    }
    double continuation = exp(-_r*dt)*(sum/nbBranches);                   // e^(−r·dt) × moyenne des successeurs

    return std::max(intrinsic,continuation) ;                                  // le max des deux, comme en CRR
}

double AmericanMCPricer::priceRandomTree(int nbBranches, int nbTrees) {
    // On construit nbTrees arbres indépendants, et on fait la moyenne de leurs prix
    double sum = 0.0;
    for (int t = 0; t < nbTrees; ++t)
        sum += randomTreeNode(_S0 , 0 , nbBranches);   // la racine : S0 à la date 0
    return sum / nbTrees;
}
