#ifndef RPN_HPP
#define RPN_HPP

#include <list>
#include <stack>
#include <string>

class RPN
{
public:
	RPN();
	RPN(const RPN& other);
	RPN& operator=(const RPN& other);
	~RPN();

	long evaluate(const std::string& expression) const;

private:
	typedef std::stack<long, std::list<long> > OperandStack;

	static long popOperand(OperandStack& operands);
	static long apply(char op, long lhs, long rhs);
};

#endif
