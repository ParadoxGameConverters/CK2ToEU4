#include "Domain.h"
#include "../Titles/Liege.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

CK2::Domain::Domain(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK2::Domain::registerKeys()
{
	registerKeyword("capital", [this](const std::string& unused, std::istream& theStream) {
		const commonItems::singleString capitalStr(theStream);
		capital = std::pair(capitalStr.getString(), nullptr);
	});
	registerKeyword("primary", [this](const std::string& unused, std::istream& theStream) {
		const commonItems::stringOfItem primTitleItem(theStream);
		if (!primTitleItem.foundScalar())
		{
			std::stringstream tempStream(primTitleItem.getString());
			auto newPrimTitle = std::make_shared<Liege>(tempStream);
			primaryTitle = std::pair(newPrimTitle->getTitle().first, newPrimTitle);
		}
		else
		{
			auto newPrimTitle = std::make_shared<Liege>(*primTitleItem.getScalar());
			primaryTitle = std::pair(newPrimTitle->getTitle().first, newPrimTitle);
		}
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
