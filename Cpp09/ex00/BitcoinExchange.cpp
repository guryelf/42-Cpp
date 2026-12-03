#include "BitcoinExchange.hpp"

#include <cctype>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

static const char* const DATABASE_HEADER = "date,exchange_rate";
static const char* const INPUT_HEADER = "date | value";
static const double MAX_VALUE = 1000.0;

static int digitsToInt(const std::string& text, std::string::size_type start,
	std::string::size_type length)
{
	int value = 0;
	for (std::string::size_type i = start; i < start + length; ++i)
		value = value * 10 + (text[i] - '0');
	return value;
}

static std::string databaseError(const std::string& reason, std::size_t lineNumber,
	const std::string& line)
{
	std::ostringstream message;
	message << "Error: " << reason << " at database line " << lineNumber << ": " << line;
	return message.str();
}

BitcoinExchange::BitcoinExchange()
{
}

BitcoinExchange::BitcoinExchange(const std::string& databasePath)
{
	loadDatabase(databasePath);
}

BitcoinExchange::BitcoinExchange(const BitcoinExchange& other)
	: _rates(other._rates)
{
}

BitcoinExchange& BitcoinExchange::operator=(const BitcoinExchange& other)
{
	if (this != &other)
		_rates = other._rates;
	return *this;
}

BitcoinExchange::~BitcoinExchange()
{
}

void BitcoinExchange::loadDatabase(const std::string& path)
{
	std::ifstream file(path.c_str());
	if (!file.is_open())
		throw std::runtime_error("Error: could not open database " + path + ".");

	std::string line;
	if (!std::getline(file, line))
	{
		if (file.bad())
			throw std::runtime_error("Error: could not read database " + path + ".");
		throw std::runtime_error("Error: database " + path + " is empty.");
	}
	stripCarriageReturn(line);
	if (line != DATABASE_HEADER)
		throw std::runtime_error("Error: database header must be \""
			+ std::string(DATABASE_HEADER) + "\".");

	RateMap rates; // filled aside so a failed load leaves *this unchanged
	std::size_t lineNumber = 1;
	while (std::getline(file, line))
	{
		++lineNumber;
		stripCarriageReturn(line);
		if (line.empty())
			continue;

		const std::string::size_type comma = line.find(',');
		int date;
		double rate;
		if (comma == std::string::npos || !parseDate(line.substr(0, comma), date)
			|| !parseNumber(line.substr(comma + 1), rate) || rate < 0)
			throw std::runtime_error(databaseError("invalid row", lineNumber, line));
		if (!rates.insert(std::make_pair(date, rate)).second)
			throw std::runtime_error(databaseError("duplicate date", lineNumber, line));
	}
	if (file.bad())
		throw std::runtime_error("Error: could not read database " + path + ".");
	if (rates.empty())
		throw std::runtime_error("Error: database " + path + " has no rates.");
	_rates.swap(rates);
}

void BitcoinExchange::processFile(const std::string& path) const
{
	std::ifstream file(path.c_str());
	if (!file.is_open())
		throw std::runtime_error("Error: could not open file.");

	std::string line;
	bool firstLine = true;
	while (std::getline(file, line))
	{
		stripCarriageReturn(line);
		if (firstLine)
		{
			firstLine = false;
			if (line == INPUT_HEADER)
				continue;
		}
		processLine(line);
	}
	if (file.bad())
		throw std::runtime_error("Error: could not read file.");
}

void BitcoinExchange::processLine(const std::string& line) const
{
	const std::string::size_type separator = line.find(" | ");
	if (separator == std::string::npos)
	{
		std::cout << "Error: bad input => " << line << std::endl;
		return;
	}

	const std::string date = line.substr(0, separator);
	int dateKey;
	double value;
	if (!parseDate(date, dateKey) ||!parseNumber(line.substr(separator + 3), value))
	{
		std::cout << "Error: bad input => " << line << std::endl;
		return;
	}
	if (value < 0)
	{
		std::cout << "Error: not a positive number." << std::endl;
		return;
	}
	if (value > MAX_VALUE)
	{
		std::cout << "Error: too large a number." << std::endl;
		return;
	}

	double rate;
	if (!findRate(dateKey, rate))
	{
		std::cout << "Error: no exchange rate available for => " << date << std::endl;
		return;
	}

	std::ostringstream result;
	result << std::setprecision(10) << date << " => " << value << " = " << value * rate;
	std::cout << result.str() << std::endl;
}

bool BitcoinExchange::findRate(int date, double& rate) const
{
	RateMap::const_iterator it = _rates.upper_bound(date); // first date strictly after `date`
	if (it == _rates.begin())
		return false;
	--it;
	rate = it->second;
	return true;
}

// Validates a "YYYY-MM-DD" date and, on success, stores it in `date` as the
// integer YYYYMMDD, which sorts in calendar order (max 99991231 fits an int).
bool BitcoinExchange::parseDate(const std::string& text, int& date)
{
	if (text.size() != 10 || text[4] != '-' || text[7] != '-')
		return false;
	for (std::string::size_type i = 0; i < text.size(); ++i)
	{
		if (i != 4 && i != 7 && !std::isdigit(static_cast<unsigned char>(text[i])))
			return false;
	}

	const int year = digitsToInt(text, 0, 4);
	const int month = digitsToInt(text, 5, 2);
	const int day = digitsToInt(text, 8, 2);
	if (month < 1 || month > 12 || day < 1)
		return false;

	static const int daysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	const bool leapYear = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
	const int lastDay = (month == 2 && leapYear) ? 29 : daysInMonth[month - 1];
	if (day > lastDay)
		return false;

	date = year * 10000 + month * 100 + day;
	return true;
}


bool BitcoinExchange::parseNumber(const std::string& text, double& value)
{
	std::string::size_type i = 0;
	if (i < text.size() && (text[i] == '+' || text[i] == '-'))
		++i;
	std::string::size_type digits = 0;
	bool seenDot = false;
	for (; i < text.size(); ++i)
	{
		if (std::isdigit(static_cast<unsigned char>(text[i])))
			++digits;
		else if (text[i] == '.' && !seenDot)
			seenDot = true;
		else
			return false;
	}
	if (digits == 0)
		return false;

	std::istringstream stream(text);
	if (!(stream >> value))
	{
		const double huge = std::numeric_limits<double>::max();
		value = (text[0] == '-') ? -huge : huge;
	}
	if (value == 0)
		value = 0;
	return true;
}

void BitcoinExchange::stripCarriageReturn(std::string& line)
{
	if (!line.empty() && line[line.size() - 1] == '\r')
		line.erase(line.size() - 1);
}
