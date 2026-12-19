
#include <iostream>
#include "Option.h"
#include "AmericanMCPricer.h"
#include <stdexcept>

#include "MT.h"
#include<cmath>
#include<algorithm>
#include <vector>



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











//pricer une optiopn americaine avec bcp de dates dexercices pour se rapprocher de la vrai amercaine 
//k'arbre aleatoire y arrivaigt mal limite à 3ou 4dates 
//Avec longstaff on peut prendre plusieurs valeurs sans probleme

//a chaque date don decide si on exerce ou attent :
    //exercer si h(St)>E(valeur future actualise|St) :: continuation C(St)
//etant donne que avec monte carlo chaque chemin n'a q'un futur on nnepeut pas caluler l'esperance conditionnelle chemin par chemin
//En utilisant le futur du chemin lui même reviendrait a decider en connaisssant lavenir
// pour cela il faut apprendre C(S) par regression :: deux chemins qui ont le même prix ajd ont la même esperance de gain futur
// dû au fait que sous black scholes le futur S ne depends que de sa valeur presente 

//Markov-Matingale et Surmartingale
//C(S) par une regression des moindres carrées
// 
// 
//

double AmericanMCPricer::priceLongstaffSchwartz(int nbPaths) {
    double T = _option->getExpiry();
    double dt = T/_m ;

    // 1. Simuler et stocker les chemins : paths[i][k] = prix du chemin i à la date t_k
    std::vector<std::vector<double>> paths(nbPaths, std::vector<double>(_m + 1));
    for (int i = 0; i < nbPaths; ++i) {
        paths[i][0] = _S0;                       // tous les chemins partent de S0
        for (int k = 1; k <= _m; ++k)
            paths[i][k] = paths[i][k-1]*(exp((_r - (0.5) * _sigma * _sigma) * dt + _sigma * sqrt(dt) * MT::rand_norm()));                   // même formule que Sj dans randomTreeNode
    }

    // (la suite viendra ensuite)
    //cash flows à l'echeance 
    //on a besoin de deux tableaux  un pour les cash flow et un pour les date a laquelle le cash flow est percu
    //    // 2. À l'échéance : chaque chemin touche h(S_{t_m}), à la date m
    std::vector<double> CF(nbPaths);        // cash-flow de chaque chemin
    std::vector<int> tau(nbPaths, _m );     // date d'exercice de chaque chemin (au départ : l'échéance)
    for (int i = 0; i < nbPaths; ++i)
        CF[i] = _option->payoff(paths[i][_m]);                        // payoff au prix final du chemin i
   
    
    
    //a cette etape on remonte de k = m-1 jusqu'à 1 et à chaque date on 
    // rassembler les données prix x=S/S0 cash flow futur actualisé jusqa tk
    // regresser et obtenir C(x)
    // sur chaque chemin si h(S)>C(x) on exerce maintenant
    // 
    //
    
        // 3. Remontée dans le temps : k = m-1, ..., 1
    for (int k = _m - 1; k >= 1; --k) {

        // 3a. Données de la régression : uniquement les chemins dans la monnaie
        std::vector<int> itm;           // indices des chemins dans la monnaie
        std::vector<double> X, Y;       // X = S/S0 (normalisé), Y = cash-flow futur actualisé jusqu'à t_k
        for (int i = 0; i < nbPaths; ++i) {
            double S = paths[i][k];
            if (_option->payoff(S) > 0.0) {
                itm.push_back(i);
                X.push_back(S / _S0);
                Y.push_back(CF[i] * std::exp(-_r * (tau[i] - k) * dt)); // CF[i] actualisé de la date tau[i] jusqu'à la date k
            }
        }
        if (itm.size() < 3) continue;   // pas assez de points pour une régression à 3 paramètres

        // 3b. Régression : C(x) = beta0 + beta1·x + beta2·x²
        double beta[3];
        regress(X, Y, beta);

        // 3c. Décision d'exercice sur chaque chemin dans la monnaie
        for (size_t j = 0; j < itm.size(); ++j) {
            int i = itm[j];
            double x = X[j];
            double continuation = beta[0] + beta[1] * x + beta[2] * x * x;  // C(x)
            double intrinsic = _option->payoff(paths[i][k]);
            if (intrinsic > continuation) {
                CF[i] = intrinsic; // on exerce : nouveau cash-flow
                tau[i] = k;    // perçu à la date k
            }
        }
    }

    // 4. Prix : moyenne des cash-flows actualisés jusqu'à t = 0
    double sum = 0.0;
    for (int i = 0; i < nbPaths; ++i)
        sum += CF[i] * std::exp(-_r * tau[i] * dt);  // CF[i] actualisé de tau[i] jusqu'à 0
    double price = sum / nbPaths;

    // En t = 0, on peut aussi exercer immédiatement
    return std::max(_option->payoff(_S0), price);
}












// Déterminant d'une matrice 3x3 (règle de Sarrus)
static double det3(const double M[3][3]) {
    return M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1])
        - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0])
        + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
}

void AmericanMCPricer::regress(const std::vector<double>& x, const std::vector<double>& y, double beta[3]) {
    // 1. Les sommes des équations normales : s[p] = Σ x^p (p = 0..4), t[p] = Σ x^p · y (p = 0..2)
    double s[5] = { 0, 0, 0, 0, 0 };
    double t[3] = { 0, 0, 0 };
    for (size_t i = 0; i < x.size(); ++i) {
        double xp = 1.0;                         // x^p, en commençant par x^0 = 1
        for (int p = 0; p < 5; ++p) {
            s[p] += xp;
            if (p < 3) t[p] += xp * y[i];
            xp *= x[i];
        }
    }

    // 2. Le système A·beta = t, avec A[i][j] = Σ x^(i+j)
    double A[3][3] = { { s[0], s[1], s[2] },
                       { s[1], s[2], s[3] },
                       { s[2], s[3], s[4] } };

    // 3. Résolution par la règle de Cramer : beta_j = det(A avec la colonne j remplacée par t) / det(A)
    double d = det3(A);
    for (int j = 0; j < 3; ++j) {
        double Aj[3][3];
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                Aj[r][c] = (c == j) ? t[r] : A[r][c];
        beta[j] = (d != 0.0) ? det3(Aj) / d : 0.0;   // d = 0 : pas assez de points, on renvoie 0
    }
}


