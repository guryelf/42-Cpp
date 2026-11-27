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
	typedef std::map<std::string, double> RateMap;

	RateMap _rates;

	void processLine(const std::string& line) const;
	bool findRate(const std::string& date, double& rate) const;

	static bool isValidDate(const std::string& date);
	static bool parseNumber(const std::string& text, double& value);
	static void stripCarriageReturn(std::string& line);
};

#endif
