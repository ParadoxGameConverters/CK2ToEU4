#ifndef WONDER_TYPES_MAPPER_H
#define WONDER_TYPES_MAPPER_H

#include "Parser.h"
#include "WonderTypesMapping.h"
#include <map>
#include <optional>
#include <set>

namespace mappers
{
// How unfinished CK2 wonders are completed and named. Premade wonders already have an EU4 monument.
class WonderTypesMapper: commonItems::parser
{
  public:
	WonderTypesMapper();
	explicit WonderTypesMapper(std::istream& theStream);

	[[nodiscard]] bool isPremade(const std::string& type) const { return premade.contains(type); }
	[[nodiscard]] std::optional<WonderTypesMapping> getWonderType(const std::string& type) const;
	[[nodiscard]] const auto& getPremade() const { return premade; }

  private:
	void registerKeys();

	std::set<std::string> premade;
	std::map<std::string, WonderTypesMapping> wonderTypes;
};

// Replaces $PROVINCE$, $BUILDER$ and $REALM$ in a name template.
[[nodiscard]] std::string fillWonderName(std::string name, const std::string& province, const std::string& builder, const std::string& realm);
} // namespace mappers

#endif // WONDER_TYPES_MAPPER_H
