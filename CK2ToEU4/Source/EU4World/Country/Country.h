#ifndef EU4_COUNTRY_H
#define EU4_COUNTRY_H

#include "../../CK2World/Titles/Title.h"
#include "../../Configuration/Configuration.h"
#include "../../Mappers/LocalizationMapper/LocalizationMapper.h"
#include "../../Mappers/RegionMapper/RegionMapper.h"
#include "CountryDetails.h"
#include <memory>
#include <string>

namespace mappers
{
class GovernmentsMapper;
class ReligionMapper;
class CultureMapper;
class ColorScraper;
class ProvinceMapper;
class RulerPersonalitiesMapper;
class ReformMapper;
class DynasticNamesMapper;
class GroupScraper;
struct ReformContext;
} // namespace mappers

namespace EU4
{
class Province;
class Country
{
  public:
	Country() = default;

	Country(std::string theTag, const std::filesystem::path& filePath);
	void loadHistory(const std::filesystem::path& filePath);
	void initializeFromTitle(std::string theTag,
		 std::shared_ptr<CK2::Title> theTitle,
		 const mappers::GovernmentsMapper& governmentsMapper,
		 const mappers::ReligionMapper& religionMapper,
		 const mappers::CultureMapper& cultureMapper,
		 const mappers::ProvinceMapper& provinceMapper,
		 const mappers::ColorScraper& colorScraper,
		 const mappers::LocalizationMapper& localizationMapper,
		 const mappers::DynasticNamesMapper& dynasticNamesMapper,
		 const mappers::RulerPersonalitiesMapper& rulerPersonalitiesMapper,
		 Configuration::STARTDATE startDateOption,
		 date theConversionDate);
	void initializeRulers(const mappers::ReligionMapper& religionMapper,
		 const mappers::CultureMapper& cultureMapper,
		 const mappers::RulerPersonalitiesMapper& rulerPersonalitiesMapper,
		 Configuration::STARTDATE startDateOption,
		 const date& theConversionDate);
	void initializeAdvisers(const mappers::ReligionMapper& religionMapper,
		 const mappers::CultureMapper& cultureMapper,
		 Configuration::STARTDATE startDateOption,
		 const date& theConversionDate);

	void outputCommons(std::ostream& output) const;
	void outputAdvisers(std::ostream& output) const;

	[[nodiscard]] const auto& getCommonCountryFile() const { return commonCountryFile; }
	[[nodiscard]] const auto& getHistoryCountryFile() const { return historyCountryFile; }
	[[nodiscard]] const auto& getLocalizations() const { return localizations; }
	[[nodiscard]] const auto& getPrimaryCulture() const { return details.primaryCulture; }
	[[nodiscard]] const auto& getMajorityReligion() const { return details.majorityReligion; }
	[[nodiscard]] const auto& getReligion() const { return details.religion; }
	[[nodiscard]] const auto& getTechGroup() const { return details.technologyGroup; }
	[[nodiscard]] const auto& getGFX() const { return details.graphicalCulture; }
	[[nodiscard]] const auto& getProvinces() const { return provinces; }
	[[nodiscard]] const auto& getTitle() const { return title; }
	[[nodiscard]] const auto& getGovernment() const { return details.government; }
	[[nodiscard]] const auto& getGovernmentReforms() const { return details.reforms; }
	[[nodiscard]] const auto& getTag() const { return tag; }
	[[nodiscard]] const auto& getAdvisers() const { return details.advisers; }
	[[nodiscard]] auto getConversionDate() const { return conversionDate; }
	[[nodiscard]] auto isExcommunicated() const { return details.excommunicated; }
	[[nodiscard]] auto isHREEmperor() const { return details.holyRomanEmperor; }
	[[nodiscard]] auto isHREElector() const { return details.elector; }
	[[nodiscard]] auto isinHRE() const { return details.inHRE; }
	[[nodiscard]] auto isSunsetCountry() const { return details.isSunsetCountry; }
	[[nodiscard]] auto getCapitalID() const { return details.capital; }
	[[nodiscard]] auto getDynastyID() const { return details.dynastyID; }
	[[nodiscard]] auto getHasDynastyName() const { return details.hasDynastyName; }

	[[nodiscard]] int getDevelopment() const;

	bool verifyCapital(const mappers::ProvinceMapper& provinceMapper);

	void registerProvince(std::pair<int, std::shared_ptr<Province>> theProvince) { provinces.insert(std::move(theProvince)); }
	void setPrimaryCulture(const std::string& culture);
	void addAcceptedCulture(const std::string& culture) { details.acceptedCultures.emplace(culture); }
	void setAcceptedCultures();
	void setMajorityReligion(const std::string& religion);
	void setReligion(const std::string& religion);
	void overrideReforms(const std::string& reform) { details.reforms = {reform}; }
	void setGovernment(const std::string& government) { details.government = government; }
	void setSunsetCountry(bool isSunsetCountry) { details.isSunsetCountry = isSunsetCountry; }
	void setElector() { details.elector = true; }
	void setTechGroup(const std::string& tech) { details.technologyGroup = tech; }
	void setGFX(const std::string& gfx) { details.graphicalCulture = gfx; }
	void clearProvinces() { provinces.clear(); }
	void annexCountry(const std::pair<std::string, std::shared_ptr<Country>>& theCountry);
	void setMonarch(const Character& monarch) { details.monarch = monarch; }
	void clearHistoryLessons() { details.historyLessons.clear(); }
	void setConversionDate(date theDate) { conversionDate = theDate; }
	void clearExcommunicated() { details.excommunicated = false; }
	void setLocalizations(const mappers::LocBlock& newBlock);
	void correctRoyaltyToBuddhism();
	void setMercantilism(int mercantilism) { details.mercantilism = mercantilism; }

	void assignReforms(const mappers::ReformMapper& reformMapper,
		 const std::shared_ptr<mappers::RegionMapper>& regionMapper,
		 const mappers::GroupScraper& religionGroups,
		 const mappers::GroupScraper& cultureGroups);

	friend std::ostream& operator<<(std::ostream& output, const Country& versionParser);

  private:
	void initializeGovernment(const mappers::GovernmentsMapper& governmentsMapper);
	void initializeFaithAndCulture(const mappers::ReligionMapper& religionMapper,
		 const mappers::CultureMapper& cultureMapper,
		 const mappers::ProvinceMapper& provinceMapper);
	void resetHistoryDetails();
	void initializeCommons(const mappers::CultureMapper& cultureMapper, const mappers::ColorScraper& colorScraper);
	void initializeMonarchNames();
	void initializeMisc();
	[[nodiscard]] std::string getHolderDynastyName() const;
	bool setNameLocalization(const mappers::LocalizationMapper& localizationMapper, const mappers::DynasticNamesMapper& dynasticNamesMapper);
	bool setAdjectiveLocalization(const mappers::LocalizationMapper& localizationMapper, const mappers::DynasticNamesMapper& dynasticNamesMapper);
	void setIdeaLocalizations();

	[[nodiscard]] std::string findMajorityReligion() const;
	[[nodiscard]] mappers::ReformContext buildReformContext(const std::shared_ptr<mappers::RegionMapper>& regionMapper,
		 const mappers::GroupScraper& religionGroups,
		 const mappers::GroupScraper& cultureGroups) const;

	[[nodiscard]] date normalizeDate(const date& incomingDate,
		 Configuration::STARTDATE startDateOption,
		 const date& theConversionDate) const; // Uses bookmark date to shift dates if required.

	std::string tag;
	std::filesystem::path commonCountryFile;
	std::filesystem::path historyCountryFile;
	date conversionDate; // for dating the monarchs in history file.
	CountryDetails details;

	std::pair<std::string, std::shared_ptr<CK2::Title>> title;
	std::map<std::string, mappers::LocBlock> localizations;
	std::map<int, std::shared_ptr<Province>> provinces;
};
} // namespace EU4

#endif // EU4_COUNTRY_H
