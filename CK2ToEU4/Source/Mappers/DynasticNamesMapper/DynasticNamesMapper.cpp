#include "DynasticNamesMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

mappers::DynasticNamesMapper::DynasticNamesMapper()
{
	Log(LogLevel::Info) << "-> Parsing dynastic names.";
	registerKeys();
	parseFile("configurables/dynastic_names.txt");
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> " << cultures.size() << " cultures name their realms after dynasties.";
}

mappers::DynasticNamesMapper::DynasticNamesMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::DynasticNamesMapper::registerKeys()
{
	registerKeyword("cultures", [this](std::istream& theStream) {
		const auto& theCultures = commonItems::stringList(theStream).getStrings();
		cultures.insert(theCultures.begin(), theCultures.end());
	});
	registerKeyword("excluded_titles", [this](std::istream& theStream) {
		const auto& theTitles = commonItems::stringList(theStream).getStrings();
		excludedTitles.insert(theTitles.begin(), theTitles.end());
	});
	registerKeyword("excluded_adjective_titles", [this](std::istream& theStream) {
		const auto& theTitles = commonItems::stringList(theStream).getStrings();
		excludedAdjectiveTitles.insert(theTitles.begin(), theTitles.end());
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

namespace
{
bool isKingdomOrEmpire(const std::string& title)
{
	return title.starts_with("k_") || title.starts_with("e_");
}
} // namespace

bool mappers::DynasticNamesMapper::usesDynasticName(const std::string& culture, const std::string& title) const
{
	return cultures.contains(culture) && !excludedTitles.contains(title) && isKingdomOrEmpire(title);
}

bool mappers::DynasticNamesMapper::usesDynasticAdjective(const std::string& culture, const std::string& title) const
{
	return cultures.contains(culture) && !excludedAdjectiveTitles.contains(title) && isKingdomOrEmpire(title);
}
