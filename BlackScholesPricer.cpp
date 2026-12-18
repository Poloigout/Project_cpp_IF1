#include "BlackScholesPricer.h"
#include <iostream>
#include <cmath>
#include <algorithm>

BlackScholesPricer::BlackScholesPricer(EuropeanVanillaOption* option, double price,
	double interest, double vol)
	: _option(option), _digital(nullptr), asset_price(price), interest_rate(interest), volatility(vol) {
}

BlackScholesPricer::BlackScholesPricer(EuropeanDigitalOption* option, double price,
	double interest, double vol)
	: _option(nullptr), _digital(option), asset_price(price), interest_rate(interest), volatility(vol) {
}

static double normal_cdf(double x) {
	return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

static double normal_pdf(double x) {
	const double pi = 3.14159265358979323846;
	return std::exp(-0.5 * x * x) / std::sqrt(2.0 * pi);
}

double BlackScholesPricer::operator()() const {

	if (_digital != nullptr) {
		double T = _digital->getExpiry();
		double K = _digital->_strike;
		double d2 = (std::log(asset_price / K) + (interest_rate - (volatility * volatility) / 2.0) * T) / (volatility * std::sqrt(T));
		double disc = std::exp(-interest_rate * T);
		if (_digital->GetOptionType() == optionType::Call) {
			return disc * normal_cdf(d2);
		}
		return disc * normal_cdf(-d2);
	}

	double d1 = (std::log(asset_price / _option->_strike) + (interest_rate + (volatility * volatility) / 2) * (_option->getExpiry())) / (volatility * std::sqrt(_option->getExpiry()));
	double d2 = d1 - volatility * std::sqrt(_option->getExpiry());
	double price = 0.0;
	if (_option->GetOptionType() == optionType::Call) {
		price = normal_cdf(d1) * asset_price - normal_cdf(d2) * _option->_strike * std::exp(-interest_rate * _option->getExpiry());
	}
	else {
		price = normal_cdf(-d2) * _option->_strike * std::exp(-interest_rate * _option->getExpiry()) - normal_cdf(-d1) * asset_price;
	}

	return price;
}

double BlackScholesPricer::delta() const {

	if (_digital != nullptr) {
		double T = _digital->getExpiry();
		double K = _digital->_strike;
		double sqrtT = std::sqrt(T);
		double d2 = (std::log(asset_price / K) + (interest_rate - (volatility * volatility) / 2.0) * T) / (volatility * sqrtT);
		double value = std::exp(-interest_rate * T) * normal_pdf(d2) / (asset_price * volatility * sqrtT);
		if (_digital->GetOptionType() == optionType::Call) {
			return value;
		}
		return -value;
	}

	double d1 = (std::log(asset_price / _option->_strike) + (interest_rate + volatility * volatility / 2.0) * (_option->getExpiry())) / (volatility * std::sqrt(_option->getExpiry()));
	if (_option->GetOptionType() == optionType::Call) {
		return normal_cdf(d1);
	}
	return normal_cdf(d1) - 1.0;
}