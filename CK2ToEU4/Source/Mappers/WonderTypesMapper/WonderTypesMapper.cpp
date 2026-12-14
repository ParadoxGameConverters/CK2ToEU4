#include "WonderTypesMapper.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "ParserHelpers.h"

mappers::WonderTypesMapper::WonderTypesMapper()
{
	Log(LogLevel::Info) << "-> Parsing wonder types.";
	registerKeys();
	parseFile("configurables/wonder_types.txt");
	clearRegisteredKeywords();
	Log(LogLevel::Info) << "<> Loaded " << wonderTypes.size() << " wonder types and " << premade.size() << " premade wonders.";
}

mappers::WonderTypesMapper::WonderTypesMapper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::WonderTypesMapper::registerKeys()
{
	registerKeyword("premade", [this](std::istream& theStream) {
		const auto& types = commonItems::stringList(theStream).getStrings();
		premade.insert(types.begin(), types.end());
	});
	registerKeyword("link", [this](std::istream& theStream) {
		const WonderTypesMapping mapping(theStream);
		if (!mapping.getType().empty())
			wonderTypes[mapping.getType()] = mapping;
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

std::optional<mappers::WonderTypesMapping> mappers::WonderTypesMapper::getWonderType(const std::string& type) const
{
	if (const auto& typeItr = wonderTypes.find(type); typeItr != wonderTypes.end())
		return typeItr->second;
	return std::nullopt;
}

std::string mappers::fillWonderName(std::string name, const std::string& province, const std::string& builder, const std::string& realm)
{
	for (const auto& [placeholder, value]: {std::pair<std::string, std::string>{"$PROVINCE$", province}, {"$BUILDER$", builder}, {"$REALM$", realm}})
		for (auto position = name.find(placeholder); position != std::string::npos; position = name.find(placeholder, position + value.size()))
			name.replace(position, placeholder.size(), value);
	return name;
}
