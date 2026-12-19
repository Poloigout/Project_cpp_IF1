#pragma once

#include "EuropeanVanillaOption.h"
#include "EuropeanDigitalOption.h"
class BlackScholesPricer {
private:
	EuropeanVanillaOption* _option;      // nul si on price une digitale
	EuropeanDigitalOption* _digital;     // nul si on price une vanille
	double asset_price;
	double interest_rate;
	double volatility;
public:
	BlackScholesPricer(EuropeanVanillaOption* option, double asset_price,
		double interest_rate, double volatility);
	BlackScholesPricer(EuropeanDigitalOption* option, double asset_price,
		double interest_rate, double volatility);
	double operator()() const;
	double delta() const;
};