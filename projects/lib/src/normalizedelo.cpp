/*
    This file is part of Cute Chess.
    Copyright (C) 2008-2018 Cute Chess authors

    Cute Chess is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Cute Chess is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Cute Chess.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "normalizedelo.h"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <QtGlobal>

namespace {

// The normalized Elo of a result with an average of one standard deviation
// above 50%
const double s_scale = 800.0 / std::log(10.0);

struct Moments
{
	double mean;
	double stdev;
};

// The score of a result, from 0 to 1
double score(int index, int size)
{
	return double(index) / (size - 1);
}

Moments moments(const QVector<double>& weights)
{
	const int size = int(weights.size());
	const double total = std::accumulate(weights.begin(), weights.end(), 0.0);
	double mean = 0.0;
	for (int i = 0; i < size; i++)
		mean += weights[i] / total * score(i, size);
	double variance = 0.0;
	for (int i = 0; i < size; i++)
		variance += weights[i] / total * std::pow(score(i, size) - mean, 2.0);
	return { mean, std::sqrt(variance) };
}

} // anonymous namespace

NormalizedElo::NormalizedElo(const QVector<int>& counts)
	: m_counts(counts.begin(), counts.end()),
	  m_total(std::accumulate(counts.begin(), counts.end(), 0.0))
{
	Q_ASSERT(counts.size() == 3);
}

double NormalizedElo::diff() const
{
	const Moments m = moments(m_counts);
	return (m.mean - 0.5) / m.stdev * s_scale;
}

double NormalizedElo::errorMargin() const
{
	return 1.96 * s_scale / std::sqrt(m_total);
}

double NormalizedElo::llr(double elo0, double elo1) const
{
	const QVector<double> p0 = probabilities(elo0);
	const QVector<double> p1 = probabilities(elo1);

	double sum = 0.0;
	for (int i = 0; i < m_counts.size(); i++)
		sum += (m_counts[i] + 0.5) * std::log(p1[i] / p0[i]);
	return sum;
}

// See section 4.1 of "Comments on normalized Elo" by Michel Van den Bergh. The
// condition that the average is a number of standard deviations above 50% isn't
// linear in the probabilities, so it's replaced with one that is, at the
// previous estimate.
QVector<double> NormalizedElo::probabilities(double elo) const
{
	const int size = int(m_counts.size());
	const double t = elo / s_scale;

	// We add half a point to each class as Sprt does, because no
	// probability can be zero
	QVector<double> observed(size);
	for (int i = 0; i < size; i++)
		observed[i] = (m_counts[i] + 0.5) / (m_total + 0.5 * size);

	QVector<double> p(size, 1.0 / size);
	for (int iteration = 0; iteration < 20; iteration++)
	{
		const Moments m = moments(p);
		QVector<double> phi(size);
		for (int i = 0; i < size; i++)
		{
			const double x = score(i, size);
			phi[i] = x - 0.5 - 0.5 * t * m.stdev
			       * (1.0 + std::pow((x - m.mean) / m.stdev, 2.0));
		}
		const auto range = std::minmax_element(phi.begin(), phi.end());
		if (*range.first >= 0.0 || *range.second <= 0.0)
			break;

		// The sum decreases from infinity to minus infinity between
		// these limits
		double low = -1.0 / *range.second;
		double high = -1.0 / *range.first;
		for (int i = 0; i < 60; i++)
		{
			const double theta = (low + high) / 2.0;
			double sum = 0.0;
			for (int j = 0; j < size; j++)
				sum += observed[j] * phi[j] / (1.0 + theta * phi[j]);
			(sum > 0.0 ? low : high) = theta;
		}

		const double theta = (low + high) / 2.0;
		double change = 0.0;
		for (int i = 0; i < size; i++)
		{
			const double next = observed[i] / (1.0 + theta * phi[i]);
			change = std::max(change, std::abs(next - p[i]));
			p[i] = next;
		}
		if (change < 1e-7)
			break;
	}

	return p;
}
