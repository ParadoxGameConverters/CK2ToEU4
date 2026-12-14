#ifndef DYNASTIC_NAMES_MAPPER_H
#define DYNASTIC_NAMES_MAPPER_H

#include "Parser.h"
#include <set>

namespace mappers
{
// Which kingdoms and empires are named after their ruling dynasty (Ottomans, Timurids).
class DynasticNamesMapper: commonItems::parser
{
  public:
	DynasticNamesMapper();
	explicit DynasticNamesMapper(std::istream& theStream);

	[[nodiscard]] bool usesDynasticName(const std::string& culture, const std::string& title) const;
	[[nodiscard]] bool usesDynasticAdjective(const std::string& culture, const std::string& title) const;

	[[nodiscard]] const auto& getCultures() const { return cultures; }
	[[nodiscard]] const auto& getExcludedTitles() const { return excludedTitles; }
	[[nodiscard]] const auto& getExcludedAdjectiveTitles() const { return excludedAdjectiveTitles; }

  private:
	void registerKeys();

	std::set<std::string> cultures;
	std::set<std::string> excludedTitles;
	std::set<std::string> excludedAdjectiveTitles;
};
} // namespace mappers

#endif // DYNASTIC_NAMES_MAPPER_H
