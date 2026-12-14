#ifndef GROUP_SCRAPER_H
#define GROUP_SCRAPER_H

#include "Parser.h"
#include <filesystem>
#include <map>
#include <optional>

namespace mappers
{
// Reads EU4 religion or culture files and remembers which group every religion or culture belongs to.
// Files loaded later override earlier ones, as a mod overrides vanilla.
class GroupScraper: commonItems::parser
{
  public:
	GroupScraper() = default;
	explicit GroupScraper(std::istream& theStream);

	void loadFolder(const std::filesystem::path& folder);

	[[nodiscard]] std::optional<std::string> getGroup(const std::string& member) const;

  private:
	void registerKeys();
	std::map<std::string, std::string> groups; // religion or culture, its group
};
} // namespace mappers

#endif // GROUP_SCRAPER_H
