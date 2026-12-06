#ifndef REFORMED_RELIGION_MAPPING
#define REFORMED_RELIGION_MAPPING
#include "Color.h"
#include "Parser.h"
#include <set>



namespace mappers
{
class ReformedReligionMapping: commonItems::parser
{
  public:
	ReformedReligionMapping() = default;
	ReformedReligionMapping(std::istream& theStream);

	[[nodiscard]] const auto& getName() const { return name; }
	void setName(std::string mod) { name = mod; }
	[[nodiscard]] short getIconNumber() const { return iconNumber; }
	void setIconNumber(int mod) { iconNumber = mod; }
	[[nodiscard]] std::optional<commonItems::Color> getColor() const { return color; }
	void setColor(std::optional<commonItems::Color> mod) { color = mod; }

	[[nodiscard]] const auto& getCountryModifiers() const { return countryModifiers; }
	void setCountryModifiers(std::string mod) { countryModifiers = mod; }
	void addCountryModifiers(std::string mod);
	[[nodiscard]] const auto& getProvinceModifiers() const { return provinceModifiers; }
	void setProvinceModifiers(std::string mod) { provinceModifiers = mod; }
	void addProvinceModifiers(std::string mod);
	[[nodiscard]] const auto& getSecondary() const { return secondary; }
	void setSecondary(std::string mod) { secondary = mod; }
	void addSecondary(std::string mod);
	[[nodiscard]] const auto& getUniqueMechanics() const { return uniqueMechanics; }
	void setUniqueMechanics(std::string mod) { uniqueMechanics = mod; }
	[[nodiscard]] const auto& getNonUniqueMechanics() const { return nonUniqueMechanics; }
	void setNonUniqueMechanics(std::string mod) { nonUniqueMechanics = mod; }
	void addNonUniqueMechanics(std::string mod);

	[[nodiscard]] const auto& getHereticStrings() const { return hereticStrings; }
	void setHereticStrings(std::string mod) { hereticStrings = mod; }

  private:
	void registerKeys();

	std::string name;
	int iconNumber = 0;
	std::optional<commonItems::Color> color;

	std::string countryModifiers;
	std::string provinceModifiers;
	std::string secondary;
	std::string uniqueMechanics;
	std::string nonUniqueMechanics;

	std::string hereticStrings;
};
} // namespace mappers

#endif // CK2_RELIGIONS_H