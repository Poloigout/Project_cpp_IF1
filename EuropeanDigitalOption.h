#pragma once
#include "Option.h"
#include "OptionType.h"
class EuropeanDigitalOption : public Option {
protected:
	double _strike;
public:
	EuropeanDigitalOption(double expiry, double strike);
	virtual optionType GetOptionType() const = 0;
	friend class BlackScholesPricer;
};