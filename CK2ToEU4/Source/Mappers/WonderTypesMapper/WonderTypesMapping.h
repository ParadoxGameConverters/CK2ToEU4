#ifndef WONDER_TYPES_MAPPING_H
#define WONDER_TYPES_MAPPING_H

#include "Parser.h"

namespace mappers
{
class WonderTypesMapping: commonItems::parser
{
  public:
	WonderTypesMapping() = default;
	explicit WonderTypesMapping(std::istream& theStream);

	[[nodiscard]] const auto& getType() const { return type; }
	[[nodiscard]] const auto& getUpgrade() const { return upgrade; }
	[[nodiscard]] const auto& getName() const { return name; }
	[[nodiscard]] const auto& getBuilderName() const { return builderName; }

  private:
	void registerKeys();

	std::string type;
	std::string upgrade;		 // prefix of the generic upgrades that fill an unfinished wonder
	std::string name;			 // name for a wonder that has none
	std::string builderName; // ditto, when we know who built it
};
} // namespace mappers

#endif // WONDER_TYPES_MAPPING_H
