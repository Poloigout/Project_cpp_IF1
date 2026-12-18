#include "EuropeanDigitalPutOption.h"

EuropeanDigitalPutOption::EuropeanDigitalPutOption(double expiry, double strike)
	: EuropeanDigitalOption(expiry, strike) {
}

optionType EuropeanDigitalPutOption::GetOptionType() const {
	return optionType::Put;
}

double EuropeanDigitalPutOption::payoff(double z) const {
	if (z <= _strike) {
		return 1.0;
	}
	return 0.0;
}