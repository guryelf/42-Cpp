#ifndef PMERGEME_HPP
#define PMERGEME_HPP

#include <cstddef>
#include <deque>
#include <string>
#include <vector>


class PmergeMe
{
public:
	PmergeMe();
	PmergeMe(const PmergeMe& other);
	PmergeMe& operator=(const PmergeMe& other);
	~PmergeMe();

	void run(int argc, char** argv);

	static void sortVector(std::vector<int>& sequence);
	static void sortDeque(std::deque<int>& sequence);

	static std::size_t comparisonCount();
	static void resetComparisonCount();

private:
	std::vector<int> _input;
	std::vector<int> _vector;
	std::deque<int> _deque;
	double _vectorMicroseconds;
	double _dequeMicroseconds;

	static std::size_t _comparisons;

	static bool isLess(int lhs, int rhs);
	static int parseToken(const std::string& token);
	static void parseInto(std::vector<int>& out, int argc, char** argv);
	static void parseInto(std::deque<int>& out, int argc, char** argv);
	static double nowMicroseconds();

	static void mergeInsertVector(std::vector<int>& data, std::size_t groupSize);
	static std::size_t searchVector(const std::vector<int>& data,
		const std::vector<std::size_t>& chain, std::size_t bound, int key);

	static void mergeInsertDeque(std::deque<int>& data, std::size_t groupSize);
	static std::size_t searchDeque(const std::deque<int>& data,
		const std::deque<std::size_t>& chain, std::size_t bound, int key);

	void print() const;
};

#endif
