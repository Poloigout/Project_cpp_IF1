#pragma once
#include "Option.h"
#include <vector>


/*
 * AmericanMCPricer : pricing d'options américaines par Monte Carlo (BONUS).
 *
 * Une option américaine peut être exercée à tout moment avant l'échéance.
 * On l'approche par une option "bermudéenne" : exercice possible seulement
 * aux m dates t_k = k * T / m  (k = 1, ..., m). Plus m est grand, plus on
 * se rapproche de l'américaine.
 *
 * Le prix se calcule en remontant le temps depuis l'échéance (programmation
 * dynamique, comme dans CRRPricer). À chaque date, on compare :
 *   - la valeur intrinsèque   h(S)                          -> exercer maintenant
 *   - la valeur de continuation E[ valeur future actualisée | S ] -> attendre
 * et on garde le maximum.
 *
 * Difficulté en Monte Carlo : un chemin simulé n'a qu'UN futur, donc on ne
 * connaît pas l'espérance conditionnelle. Deux méthodes pour l'estimer :
 *
 * 1) Arbre aléatoire (Broadie-Glasserman) -> priceRandomTree
 *    Comme un arbre CRR, mais chaque nœud a b successeurs tirés au hasard
 *    (au lieu de 2 fixés). L'espérance = moyenne des b successeurs.
 *    Limite : b^m feuilles, donc seulement peu de dates d'exercice (m petit).
 *
 * 2) Longstaff-Schwartz -> priceLongstaffSchwartz
 *    On simule N chemins indépendants. À chaque date, on estime la
 *    continuation par une régression des cash-flows futurs sur (1, S, S²).
 *    Supporte un grand nombre de dates d'exercice.
 *
 * Validation : le put américain (S0 = K = 100, r = 5 %, sigma = 20 %, T = 1)
 * doit être proche du prix CRR, environ 6.09.
 */
class AmericanMCPricer {

	private:
		Option* _option;
		double _S0;//prix initial du sous jacent
		double _r; //taux sans risque
		double _sigma ;
		int _m; //date d'exerfcices a 




		//random tree node sera utiliser pour la mthdode d Broadie...
		//sera appellee par pricerandomTree pour donner la valeur d'un noeud de l'arbre 
		//Que vaut l'option si on est au prix S à la date k 

		// Valeur H(S, k) d'un nœud de l'arbre aléatoire, au prix S et à la date t_k.
		// Fonction RÉCURSIVE :
		//   cas de base (k == m)  : H = h(S), on ne peut plus attendre 
		//   sinon  : H = max( h(S), e^(-r dt) * moyenne des H des b successeurs


		//randomTreeNode calculera le prix avec un arbre tandis que randomTree fais la moyenne sur plusieurs arbres
		//chaque arbre est un sceanrio aleatoire et randomTreeNode calcul le prix de ce scenario
		double randomTreeNode(double S, int k, int nbBranches) const;//fonction recursive



		// Régression des moindres carrés de y sur (1, x, x²) : renvoie beta[0], beta[1], beta[2]
		// tels que y ≈ beta[0] + beta[1]·x + beta[2]·x². static : n'utilise aucun membre de l'objet.
		static void regress(const std::vector<double>& x, const std::vector<double>& y, double beta[3]);

	public :
		AmericanMCPricer(Option* option, double S0, double r, double sigma, int nbSteps);

		double priceRandomTree(int nbBranches, int nbTrees);   // méthode du prof (Broadie-Glasserman)
		double priceLongstaffSchwartz(int nbPaths);             // méthode de Longstaff-Schwartz


	
		
		
		

};

