#ifndef BITCOINEXCHANGE_HPP
#define BITCOINEXCHANGE_HPP

#include <map>
#include <string>

class BitcoinExchange
{
public:
	BitcoinExchange();
	explicit BitcoinExchange(const std::string& databasePath);
	BitcoinExchange(const BitcoinExchange& other);
	BitcoinExchange& operator=(const BitcoinExchange& other);
	~BitcoinExchange();

	void loadDatabase(const std::string& path);
	void processFile(const std::string& path) const;

private:
	typedef std::map<int, double> RateMap; // key: date as YYYYMMDD

	RateMap _rates;

	void processLine(const std::string& line) const;
	bool findRate(int date, double& rate) const;

	static bool parseDate(const std::string& text, int& date);
	static bool parseNumber(const std::string& text, double& value);
	static void stripCarriageReturn(std::string& line);
};

#endif
