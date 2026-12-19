#include <chrono>
#include <iomanip>
#include <string>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>
#include "CallOption.h"
#include "PutOption.h"
#include "EuropeanDigitalCallOption.h"
#include "EuropeanDigitalPutOption.h"
#include "AsianCallOption.h"
#include "AmericanCallOption.h"
#include "AmericanPutOption.h"
#include "BlackScholesPricer.h"
#include "BlackScholesMCPricer.h"
#include "CRRPricer.h"
#include "AmericanMCPricer.h"
using Clock = std::chrono::steady_clock;
static int failures = 0;
static double since(Clock::time_point t0) { return std::chrono::duration<double>(Clock::now() - t0).count(); }
static void check(const std::string& name, bool ok, const std::string& detail = "") {
    std::cout << (ok ? "[OK]   " : "[FAIL] ") << name; if (!detail.empty()) std::cout << "   (" << detail << ")";
    std::cout << "\n"; if (!ok) ++failures;
}
static void checkNear(const std::string& name, double v, double expected, double tol) {
    check(name, std::fabs(v - expected) <= tol, "obtenu " + std::to_string(v) + ", attendu " + std::to_string(expected));
}
static void checkMC(const std::string& name, Option* opt, double ref, int n, double S0, double r, double sigma) {
    BlackScholesMCPricer mc(opt, S0, r, sigma);
    auto t0 = Clock::now(); mc.generate(n); double t = since(t0);
    auto ci = mc.confidenceInterval(); double se = (ci[1] - ci[0]) / (2 * 1.96);
    check(name, std::fabs(mc() - ref) <= 3 * se, "MC " + std::to_string(mc()) + " vs " + std::to_string(ref) + ", " + std::to_string(t) + " s");
}
int main() {
    const double S0 = 100, K = 100, r = 0.05, sigma = 0.2, T = 1.0;
    CallOption call(T, K); PutOption put(T, K);
    EuropeanDigitalCallOption dcall(T, K); EuropeanDigitalPutOption dput(T, K);
    std::cout << "=== 1. Black-Scholes ===\n";
    BlackScholesPricer bsC(&call, S0, r, sigma), bsP(&put, S0, r, sigma);
    checkNear("BS call", bsC(), 10.4506, 1e-3); checkNear("BS put", bsP(), 5.5735, 1e-3);
    checkNear("delta call", bsC.delta(), 0.6368, 1e-3); checkNear("delta put", bsP.delta(), -0.3632, 1e-3);
    checkNear("parite call-put", bsC() - bsP(), S0 - K * std::exp(-r * T), 1e-9);
    BlackScholesPricer bsDC(&dcall, S0, r, sigma), bsDP(&dput, S0, r, sigma);
    checkNear("BS digital call", bsDC(), 0.5323, 1e-3); checkNear("BS digital put", bsDP(), 0.4189, 1e-3);
    checkNear("digital call + put = e^-rT", bsDC() + bsDP(), std::exp(-r * T), 1e-9);
    checkNear("delta digital call", bsDC.delta(), 0.01876, 1e-4); checkNear("delta digital put", bsDP.delta(), -0.01876, 1e-4);
    std::cout << "\n=== 2. Monte Carlo (1 000 000 chemins) ===\n";
    checkMC("MC call vs BS", &call, bsC(), 1000000, S0, r, sigma);
    checkMC("MC put vs BS", &put, bsP(), 1000000, S0, r, sigma);
    checkMC("MC digital call vs BS", &dcall, bsDC(), 1000000, S0, r, sigma);
    std::vector<double> one = { T }; AsianCallOption asian1(one, K);
    checkMC("MC asiatique m=1 == call europeen", &asian1, bsC(), 1000000, S0, r, sigma);
    std::vector<double> monthly; for (int k = 1; k <= 12; ++k) monthly.push_back(k / 12.0);
    AsianCallOption asian12(monthly, K);
    {
        BlackScholesMCPricer mc(&asian12, S0, r, sigma); auto t0 = Clock::now(); mc.generate(200000); double t = since(t0);
        check("MC asiatique m=12 : 0 < prix < call europeen", mc() > 0 && mc() < bsC(), "prix " + std::to_string(mc()) + ", " + std::to_string(t) + " s");
    }
    {
        BlackScholesMCPricer mc(&call, S0, r, sigma); mc.generate(1000); mc.generate(2000);
        check("generate cumule getNbPaths", mc.getNbPaths() == 3000, std::to_string(mc.getNbPaths()));
    }
    {
        bool threw = false; try { BlackScholesMCPricer mc(&call, S0, r, sigma); mc(); }
        catch (const std::exception&) { threw = true; }
        check("MC sans chemin : exception", threw);
    }
    std::cout << "\n=== 3. CRR ===\n";
    AmericanPutOption aput(T, K); AmericanCallOption acall(T, K); const int N = 1000;
    {
        CRRPricer crr(&call, N, S0, r, sigma); auto t0 = Clock::now(); double p = crr(); double t = since(t0);
        checkNear("CRR call europeen vs BS (depth 1000)", p, bsC(), 0.02); std::cout << "       temps " << t << " s\n";
        checkNear("formule fermee == arbre", crr(true), p, 1e-8); checkNear("get(0,0) == prix", crr.get(0, 0), p, 1e-12);
        check("getExercise false pour une europeenne", crr.getExercise(0, 0) == false);
    }
    { CRRPricer crr(&put, N, S0, r, sigma); checkNear("CRR put europeen vs BS", crr(), bsP(), 0.02); }
    {
        CRRPricer crr(&aput, N, S0, r, sigma); auto t0 = Clock::now(); double p = crr(); double t = since(t0);
        checkNear("CRR put americain (~6.09)", p, 6.09, 0.03); std::cout << "       temps " << t << " s\n";
        check("put americain >= put europeen", p >= bsP());
        check("put americain : pas d'exercice en (0,0)", crr.getExercise(0, 0) == false);
        check("put americain : exercice en (N,0) (tres dans la monnaie)", crr.getExercise(N, 0) == true);
        check("put americain : pas d'exercice en (N,N) (hors de la monnaie)", crr.getExercise(N, N) == false);
        bool any = false; for (int n = 1; n < N && !any; ++n) for (int i = 0; i <= n; ++i) if (crr.getExercise(n, i)) { any = true; break; }
        check("put americain : exercice anticipe quelque part", any);
        bool threw = false; try { crr(true); }
        catch (const std::invalid_argument&) { threw = true; }
        check("formule fermee refusee pour une americaine", threw);
    }
    {
        CRRPricer crr(&acall, N, S0, r, sigma); CRRPricer crrE(&call, N, S0, r, sigma);
        checkNear("call americain == call europeen", crr(), crrE(), 1e-9);
    }
    {
        bool t1 = false, t2 = false;
        try { CRRPricer bad(&asian12, 100, S0, r, sigma); }
        catch (const std::invalid_argument&) { t1 = true; }
        try { CRRPricer bad(&call, 10, 100.0, 0.05, -0.05, 0.10); }
        catch (const std::invalid_argument&) { t2 = true; }
        check("CRR : exception pour une asiatique", t1); check("CRR : exception si arbitrage (R > U)", t2);
    }
    std::cout << "\n=== 4. Performance ===\n";
    { CRRPricer crr(&aput, 3000, S0, r, sigma); auto t0 = Clock::now(); double p = crr(); std::cout << "CRR put americain depth 3000 : " << p << " en " << since(t0) << " s\n"; }
    { BlackScholesMCPricer mc(&call, S0, r, sigma); auto t0 = Clock::now(); mc.generate(5000000); std::cout << "MC call 5 000 000 chemins : " << mc() << " en " << since(t0) << " s\n"; }
    
    std::cout << "\n=== 5. Bonus : MC americain ===\n";
    AmericanPutOption amPut(1.0, 100.0);
    AmericanMCPricer amc(&amPut, 100.0, 0.05, 0.2, 3);            // m = 3 dates d'exercice
    std::cout << "Arbre aleatoire (b=50, 200 arbres) : " << amc.priceRandomTree(50, 200) << "\n";
    
    
    
    AmericanMCPricer amcLS(&amPut, 100.0, 0.05, 0.2, 50);    // m = 50 dates d'exercice
    std::cout << "Longstaff-Schwartz (m=50, 100 000 chemins) : " << amcLS.priceLongstaffSchwartz(100000) << "\n";
    
    
    
    
    std::cout << "\n" << (failures == 0 ? "TOUS LES TESTS PASSENT" : std::to_string(failures) + " TEST(S) EN ECHEC") << "\n";
    return failures;


    

}