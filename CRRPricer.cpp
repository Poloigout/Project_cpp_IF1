#include "CRRPricer.h"
#include <cmath>
#include <stdexcept>

CRRPricer::CRRPricer(Option* option, int depth, double asset_price,
	double up, double down, double interest_rate)
	:_option(option), _depth(depth), _asset_price(asset_price),
	_up(up), _down(down), _interest_rate(interest_rate), _computed(false) {

	if (depth <= 0) {
		throw std::invalid_argument("CRRPricer: the depth must be positive");
	}
	if (asset_price <= 0.0) {
		throw std::invalid_argument("CRRPricer: the asset price must be positive");
	}
	if (!(up > down && down > -1.0)) {
		throw std::invalid_argument("CRRPricer: we need U > D > -1");
	}
	if (!(down < interest_rate && interest_rate < up)) {
		throw std::invalid_argument("CRRPricer: arbitrage opportunity (we need D < R < U)");
	}
	if (option->isAsianOption()) {
		throw std::invalid_argument("CRRPricer: option is an AsianOption");
	}
	_tree.setDepth(depth);
	_exercise.setDepth(depth);
}
CRRPricer::CRRPricer(Option* option, int depth, double asset_price,
	double r, double volatility)
	: CRRPricer(option, depth, asset_price,
		std::exp((r + 0.5 * volatility * volatility)* (option->getExpiry() / depth)
			+ volatility * std::sqrt(option->getExpiry() / depth)) - 1.0,
		std::exp((r + 0.5 * volatility * volatility)* (option->getExpiry() / depth)
			- volatility * std::sqrt(option->getExpiry() / depth)) - 1.0,
		std::exp(r* option->getExpiry() / depth) - 1.0) {
}


void CRRPricer::compute() {
	double q = (_interest_rate - _down) / (_up - _down);
	double ratio = (1.0 + _up) / (1.0 + _down);
	bool american = _option->isAmericanOption();

	double S = _asset_price;
	for (int k = 0; k < _depth; k++) {
		S *= (1.0 + _down);
	}

	for (int i = 0; i <= _depth; i++) {
		double intrinsic = _option->payoff(S);
		_tree.setNode(_depth, i, intrinsic);
		if (american) {
			_exercise.setNode(_depth, i, intrinsic > 0.0);
		}
		S *= ratio;
	}

	double S_n0 = _asset_price * std::pow(1.0 + _down, _depth - 1);   // S(n,0) pour n = depth-1
	for (int n = _depth - 1; n >= 0; n--) {
		double S_ni = S_n0;                                           // S(n,i), i = 0 au départ
		for (int i = 0; i <= n; i++) {
			double value = (q * _tree.getNode(n + 1, i + 1) + (1.0 - q) * _tree.getNode(n + 1, i))
				/ (1.0 + _interest_rate);
			if (american) {
				double intrinsic = _option->payoff(S_ni);
				bool exercise = (intrinsic >= value);
				_exercise.setNode(n, i, exercise);
				_tree.setNode(n, i, exercise ? intrinsic : value);
			}
			else {
				_tree.setNode(n, i, value);
			}
			S_ni *= ratio;
		}
		S_n0 /= (1.0 + _down);                                        // passe au niveau n-1
	}
	_computed = true;
}

double CRRPricer::get(int n, int i) {
	if (!_computed) {
		compute();
	}
	return _tree.getNode(n, i);
}

double CRRPricer::operator()(bool closed_form) {
	if (closed_form) {
		if (_option->isAmericanOption())
			throw std::invalid_argument("CRRPricer: closed form is not valid for American options");
		double q = (_interest_rate - _down) / (_up - _down);
		double ratio = (1.0 + _up) / (1.0 + _down);
		double sum = 0.0;


		double S = _asset_price;
		for (int k = 0; k < _depth; k++) {
			S *= (1.0 + _down);
		}

		for (int i = 0; i <= _depth; i++) {

			double log_coeff = std::lgamma(_depth + 1.0) - std::lgamma(i + 1.0) - std::lgamma(_depth - i + 1.0);
			double proba = std::exp(log_coeff + i * std::log(q) + (_depth - i) * std::log(1.0 - q));
			sum += proba * _option->payoff(S);
			S *= ratio;
		}


		for (int k = 0; k < _depth; k++) {
			sum /= (1.0 + _interest_rate);
		}
		return sum;
	}
	if (!_computed) {
		compute();
	}
	return _tree.getNode(0, 0);
}
bool CRRPricer::getExercise(int n, int i)  {
	if (! _option->isAmericanOption()) {
		return false;
	}
	if (!_computed) {
		compute();
	}
	return _exercise.getNode(n, i);
}