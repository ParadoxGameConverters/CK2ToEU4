#include "WonderTypesMapping.h"
#include "CommonRegexes.h"
#include "ParserHelpers.h"

mappers::WonderTypesMapping::WonderTypesMapping(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::WonderTypesMapping::registerKeys()
{
	registerKeyword("type", [this](std::istream& theStream) {
		type = commonItems::singleString(theStream).getString();
	});
	registerKeyword("upgrade", [this](std::istream& theStream) {
		upgrade = commonItems::singleString(theStream).getString();
	});
	registerKeyword("name", [this](std::istream& theStream) {
		name = commonItems::singleString(theStream).getString();
	});
	registerKeyword("builder_name", [this](std::istream& theStream) {
		builderName = commonItems::singleString(theStream).getString();
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}
