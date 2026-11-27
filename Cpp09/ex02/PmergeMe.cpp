#include "PmergeMe.hpp"

#include <algorithm>
#include <cctype>
#include <climits>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>


std::size_t PmergeMe::_comparisons = 0;

PmergeMe::PmergeMe()
	: _vectorMicroseconds(0), _dequeMicroseconds(0)
{
}

PmergeMe::PmergeMe(const PmergeMe& other)
	: _input(other._input), _vector(other._vector), _deque(other._deque),
	_vectorMicroseconds(other._vectorMicroseconds), _dequeMicroseconds(other._dequeMicroseconds)
{
}

PmergeMe& PmergeMe::operator=(const PmergeMe& other)
{
	if (this != &other)
	{
		_input = other._input;
		_vector = other._vector;
		_deque = other._deque;
		_vectorMicroseconds = other._vectorMicroseconds;
		_dequeMicroseconds = other._dequeMicroseconds;
	}
	return *this;
}

PmergeMe::~PmergeMe()
{
}

void PmergeMe::run(int argc, char** argv)
{
	_input.clear();
	parseInto(_input, argc, argv);

	double start = nowMicroseconds();
	_vector.clear();
	parseInto(_vector, argc, argv);
	sortVector(_vector);
	_vectorMicroseconds = nowMicroseconds() - start;

	start = nowMicroseconds();
	_deque.clear();
	parseInto(_deque, argc, argv);
	sortDeque(_deque);
	_dequeMicroseconds = nowMicroseconds() - start;

	print();
}

void PmergeMe::print() const
{
	std::cout << "Before:";
	for (std::size_t i = 0; i < _input.size(); ++i)
		std::cout << ' ' << _input[i];
	std::cout << "\nAfter: ";
	for (std::size_t i = 0; i < _vector.size(); ++i)
		std::cout << ' ' << _vector[i];
	std::cout << '\n' << std::fixed << std::setprecision(3)
		<< "Time to process a range of " << _input.size()
		<< " elements with std::vector : " << _vectorMicroseconds << " us\n"
		<< "Time to process a range of " << _input.size()
		<< " elements with std::deque  : " << _dequeMicroseconds << " us" << std::endl;
}

std::size_t PmergeMe::comparisonCount()
{
	return _comparisons;
}

void PmergeMe::resetComparisonCount()
{
	_comparisons = 0;
}

bool PmergeMe::isLess(int lhs, int rhs)
{
	++_comparisons;
	return lhs < rhs;
}

int PmergeMe::parseToken(const std::string& token)
{
	std::string::size_type i = (!token.empty() && token[0] == '+') ? 1 : 0;
	if (i == token.size())
		throw std::invalid_argument("not a number: " + token);

	int value = 0;
	for (; i < token.size(); ++i)
	{
		if (!std::isdigit(static_cast<unsigned char>(token[i])))
			throw std::invalid_argument("not a positive integer: " + token);
		const int digit = token[i] - '0';
		if (value > (INT_MAX - digit) / 10)
			throw std::invalid_argument("out of range: " + token);
		value = value * 10 + digit;
	}
	if (value == 0)
		throw std::invalid_argument("not a positive integer: " + token);
	return value;
}

void PmergeMe::parseInto(std::vector<int>& out, int argc, char** argv)
{
	for (int i = 1; i < argc; ++i)
	{
		std::istringstream words(argv[i]);
		std::string token;
		while (words >> token)
			out.push_back(parseToken(token));
	}
	if (out.empty())
		throw std::invalid_argument("no numbers given");
}

void PmergeMe::parseInto(std::deque<int>& out, int argc, char** argv)
{
	for (int i = 1; i < argc; ++i)
	{
		std::istringstream words(argv[i]);
		std::string token;
		while (words >> token)
			out.push_back(parseToken(token));
	}
	if (out.empty())
		throw std::invalid_argument("no numbers given");
}

double PmergeMe::nowMicroseconds()
{
	struct timespec now;
	clock_gettime(CLOCK_MONOTONIC, &now);
	return static_cast<double>(now.tv_sec) * 1e6 + static_cast<double>(now.tv_nsec) / 1e3;
}


void PmergeMe::sortVector(std::vector<int>& sequence)
{
	mergeInsertVector(sequence, 1);
}

void PmergeMe::mergeInsertVector(std::vector<int>& data, std::size_t groupSize)
{
	const std::size_t groupCount = data.size() / groupSize;
	if (groupCount < 2)
		return;

	// 1. Pair adjacent groups; the one with the larger key goes second.
	const std::size_t pairCount = groupCount / 2;
	for (std::size_t p = 0; p < pairCount; ++p)
	{
		const std::vector<int>::iterator first = data.begin() + 2 * p * groupSize;
		const std::vector<int>::iterator second = first + groupSize;
		if (isLess(second[groupSize - 1], first[groupSize - 1]))
			std::swap_ranges(first, second, second);
	}

	mergeInsertVector(data, groupSize * 2);

	std::vector<std::size_t> chain;
	std::vector<std::size_t> pend;
	chain.reserve(groupCount);
	pend.reserve(groupCount - pairCount);
	chain.push_back(groupSize - 1); // b1
	for (std::size_t p = 0; p < pairCount; ++p)
		chain.push_back((2 * p + 2) * groupSize - 1);
	for (std::size_t p = 1; p < pairCount; ++p)
		pend.push_back((2 * p + 1) * groupSize - 1); 
	if (groupCount % 2 != 0)
		pend.push_back(groupCount * groupSize - 1); 

	std::size_t inserted = 0;
	std::size_t previous = 1;
	std::size_t current = 3;
	while (inserted < pend.size())
	{
		const std::size_t highest = std::min(current, pend.size() + 1);
		for (std::size_t i = highest; i > previous; --i)
		{
			const std::size_t key = pend[i - 2];
			const std::size_t position = searchVector(data, chain, i + inserted, data[key]);
			chain.insert(chain.begin() + position, key);
			++inserted;
		}
		const std::size_t next = current + 2 * previous;
		previous = current;
		current = next;
	}

	std::vector<int> sorted;
	sorted.reserve(data.size());
	for (std::size_t i = 0; i < chain.size(); ++i)
	{
		const std::vector<int>::iterator groupEnd = data.begin() + chain[i] + 1;
		sorted.insert(sorted.end(), groupEnd - groupSize, groupEnd);
	}
	sorted.insert(sorted.end(), data.begin() + groupCount * groupSize, data.end());
	data.swap(sorted);
}


std::size_t PmergeMe::searchVector(const std::vector<int>& data,
	const std::vector<std::size_t>& chain, std::size_t bound, int key)
{
	std::size_t low = 0;
	std::size_t high = bound;
	while (low < high)
	{
		const std::size_t middle = low + (high - low) / 2;
		if (isLess(data[chain[middle]], key))
			low = middle + 1;
		else
			high = middle;
	}
	return low;
}


void PmergeMe::sortDeque(std::deque<int>& sequence)
{
	mergeInsertDeque(sequence, 1);
}

void PmergeMe::mergeInsertDeque(std::deque<int>& data, std::size_t groupSize)
{
	const std::size_t groupCount = data.size() / groupSize;
	if (groupCount < 2)
		return;

	const std::size_t pairCount = groupCount / 2;
	for (std::size_t p = 0; p < pairCount; ++p)
	{
		const std::deque<int>::iterator first = data.begin() + 2 * p * groupSize;
		const std::deque<int>::iterator second = first + groupSize;
		if (isLess(second[groupSize - 1], first[groupSize - 1]))
			std::swap_ranges(first, second, second);
	}

	mergeInsertDeque(data, groupSize * 2);

	std::deque<std::size_t> chain;
	std::deque<std::size_t> pend;
	chain.push_back(groupSize - 1); // b1
	for (std::size_t p = 0; p < pairCount; ++p)
		chain.push_back((2 * p + 2) * groupSize - 1);
	for (std::size_t p = 1; p < pairCount; ++p)
		pend.push_back((2 * p + 1) * groupSize - 1);
	if (groupCount % 2 != 0)
		pend.push_back(groupCount * groupSize - 1);

	std::size_t inserted = 0;
	std::size_t previous = 1;
	std::size_t current = 3;
	while (inserted < pend.size())
	{
		const std::size_t highest = std::min(current, pend.size() + 1);
		for (std::size_t i = highest; i > previous; --i)
		{
			const std::size_t key = pend[i - 2];
			const std::size_t position = searchDeque(data, chain, i + inserted, data[key]);
			chain.insert(chain.begin() + position, key);
			++inserted;
		}
		const std::size_t next = current + 2 * previous;
		previous = current;
		current = next;
	}

	std::deque<int> sorted;
	for (std::size_t i = 0; i < chain.size(); ++i)
	{
		const std::deque<int>::iterator groupEnd = data.begin() + chain[i] + 1;
		sorted.insert(sorted.end(), groupEnd - groupSize, groupEnd);
	}
	sorted.insert(sorted.end(), data.begin() + groupCount * groupSize, data.end());
	data.swap(sorted);
}

std::size_t PmergeMe::searchDeque(const std::deque<int>& data,
	const std::deque<std::size_t>& chain, std::size_t bound, int key)
{
	std::size_t low = 0;
	std::size_t high = bound;
	while (low < high)
	{
		const std::size_t middle = low + (high - low) / 2;
		if (isLess(data[chain[middle]], key))
			low = middle + 1;
		else
			high = middle;
	}
	return low;
}
