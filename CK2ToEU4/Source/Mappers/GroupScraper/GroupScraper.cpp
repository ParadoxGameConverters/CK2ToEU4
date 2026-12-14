#include "GroupScraper.h"
#include "CommonRegexes.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"

namespace
{
// Every block inside a group is a member. Settings such as flag_emblem_index_range or male_names also get in, but nobody asks for them.
class GroupMembers: commonItems::parser
{
  public:
	explicit GroupMembers(std::istream& theStream)
	{
		registerRegex(commonItems::catchallRegex, [this](const std::string& name, std::istream& memberStream) {
			if (commonItems::stringOfItem(memberStream).getString().find('{') != std::string::npos)
				members.emplace_back(name);
		});
		parseStream(theStream);
		clearRegisteredKeywords();
	}
	std::vector<std::string> members;
};
} // namespace

mappers::GroupScraper::GroupScraper(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void mappers::GroupScraper::loadFolder(const std::filesystem::path& folder)
{
	registerKeys();
	for (const auto& fileName: commonItems::GetAllFilesInFolder(folder))
		if (fileName.extension() == ".txt")
			parseFile(folder / fileName);
	clearRegisteredKeywords();
}

void mappers::GroupScraper::registerKeys()
{
	registerRegex(commonItems::catchallRegex, [this](const std::string& groupName, std::istream& theStream) {
		for (const auto& member: GroupMembers(theStream).members)
			groups[member] = groupName;
	});
}

std::optional<std::string> mappers::GroupScraper::getGroup(const std::string& member) const
{
	if (const auto& groupItr = groups.find(member); groupItr != groups.end())
		return groupItr->second;
	return std::nullopt;
}
