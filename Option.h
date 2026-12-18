#pragma once
#include <vector>
class Option {
protected:
	double _expiry;
	
public:
	Option(double);
	virtual ~Option() = default;
	double getExpiry() const;
	virtual double payoff(double) const= 0;
	virtual double payoffPath(const std::vector<double>& path) const;
	virtual bool isAsianOption() const;
	virtual bool isAmericanOption() const;
};