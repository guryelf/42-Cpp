#include "RPN.hpp"

#include <cctype>
#include <limits>
#include <sstream>
#include <stdexcept>

RPN::RPN()
{
}

RPN::RPN(const RPN&)
{
}

RPN& RPN::operator=(const RPN&)
{
	return *this;
}

RPN::~RPN()
{
}

long RPN::evaluate(const std::string& expression) const
{
	OperandStack operands; // local: nothing survives a failed evaluation
	std::istringstream tokens(expression);
	std::string token;

	while (tokens >> token)
	{
		if (token.size() != 1)
			throw std::runtime_error("invalid token: " + token);

		const char c = token[0];
		if (std::isdigit(static_cast<unsigned char>(c)))
			operands.push(c - '0');
		else if (c == '+' || c == '-' || c == '*' || c == '/')
		{
			const long rhs = popOperand(operands);
			const long lhs = popOperand(operands);
			operands.push(apply(c, lhs, rhs));
		}
		else
			throw std::runtime_error("invalid token: " + token);
	}

	const long result = popOperand(operands);
	if (!operands.empty())
		throw std::runtime_error("too many operands");
	return result;
}

long RPN::popOperand(OperandStack& operands)
{
	if (operands.empty())
		throw std::runtime_error("not enough operands");
	const long value = operands.top();
	operands.pop();
	return value;
}

long RPN::apply(char op, long lhs, long rhs)
{
	const long max = std::numeric_limits<long>::max();
	const long min = std::numeric_limits<long>::min();

	switch (op)
	{
	case '+':
		if ((rhs > 0 && lhs > max - rhs) || (rhs < 0 && lhs < min - rhs))
			throw std::overflow_error("overflow");
		return lhs + rhs;
	case '-':
		if ((rhs < 0 && lhs > max + rhs) || (rhs > 0 && lhs < min + rhs))
			throw std::overflow_error("overflow");
		return lhs - rhs;
	case '*':
		if (lhs != 0 && rhs != 0)
		{
			const bool overflows = (lhs > 0)
				? (rhs > 0 ? lhs > max / rhs : rhs < min / lhs)
				: (rhs > 0 ? lhs < min / rhs : rhs < max / lhs);
			if (overflows)
				throw std::overflow_error("overflow");
		}
		return lhs * rhs;
	case '/':
		if (rhs == 0)
			throw std::runtime_error("division by zero");
		if (lhs == min && rhs == -1)
			throw std::overflow_error("overflow");
		return lhs / rhs;
	default:
		throw std::logic_error("unknown operator");
	}
}
