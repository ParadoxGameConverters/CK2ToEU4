#include "Country.h"
#include "../../CK2World/Characters/Character.h"
#include "../../CK2World/Dynasties/Dynasty.h"
#include "../../CK2World/Provinces/Province.h"
#include "../../CK2World/Titles/Title.h"
#include "../../Mappers/ColorScraper/ColorScraper.h"
#include "../../Mappers/CultureMapper/CultureMapper.h"
#include "../../Mappers/DynasticNamesMapper/DynasticNamesMapper.h"
#include "../../Mappers/GovernmentsMapper/GovernmentsMapper.h"
#include "../../Mappers/GroupScraper/GroupScraper.h"
#include "../../Mappers/ProvinceMapper/ProvinceMapper.h"
#include "../../Mappers/ReformMapper/ReformMapper.h"
#include "../../Mappers/RegionMapper/RegionMapper.h"
#include "../../Mappers/ReligionMapper/ReligionMapper.h"
#include "../../Mappers/RulerPersonalitiesMapper/RulerPersonalitiesMapper.h"
#include "../Province/EU4Province.h"
#include "CommonFunctions.h"
#include "Log.h"
#include <cmath>
#include <ranges>

EU4::Country::Country(std::string theTag, const std::filesystem::path& filePath): tag(std::move(theTag)), commonCountryFile(filePath.filename())
{
	// Load from a country file, if one exists. Otherwise rely on defaults.
	details = CountryDetails(filePath);

	// We also must set a dummy history filepath for those countries that don't actually have a history file.
	const auto rawname = filePath.filename();

	historyCountryFile = tag + " - " + rawname.string();
}

void EU4::Country::loadHistory(const std::filesystem::path& filePath)
{
	historyCountryFile = filePath.filename();
	details.parseHistory(filePath);
}

void EU4::Country::initializeFromTitle(std::string theTag,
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
	 date theConversionDate)
{
	tag = std::move(theTag);
	if (startDateOption == Configuration::STARTDATE::CK)
		conversionDate = theConversionDate;
	else
		conversionDate = date(1444, 11, 11);
	title.first = theTitle->getName();
	title.second = std::move(theTitle);
	if (commonCountryFile.empty())
		commonCountryFile = title.first + ".txt";
	if (historyCountryFile.empty())
		historyCountryFile = tag + " - " + title.first + ".txt";

	const auto& actualHolder = title.second->getHolder().second;
	if (actualHolder->getDynasty().first)
		details.dynastyID = actualHolder->getDynasty().first;

	initializeGovernment(governmentsMapper);
	initializeFaithAndCulture(religionMapper, cultureMapper, provinceMapper);
	resetHistoryDetails();
	initializeCommons(cultureMapper, colorScraper);
	initializeMonarchNames();
	initializeMisc();

	setNameLocalization(localizationMapper, dynasticNamesMapper);
	if (setAdjectiveLocalization(localizationMapper, dynasticNamesMapper))
		setIdeaLocalizations();

	initializeRulers(religionMapper, cultureMapper, rulerPersonalitiesMapper, startDateOption, theConversionDate);
}

void EU4::Country::initializeGovernment(const mappers::GovernmentsMapper& governmentsMapper)
{
	const auto& actualHolder = title.second->getHolder().second;
	details.government.clear();
	details.reforms.clear();
	if (const auto& newGovernment = governmentsMapper.matchGovernment(actualHolder->getGovernment(), title.first); newGovernment)
	{
		details.government = newGovernment->first;
		if (!newGovernment->second.empty())
			details.reforms.insert(newGovernment->second);
	}
	else
	{
		Log(LogLevel::Warning) << "No government match for " << actualHolder->getGovernment() << " for title: " << title.first << ", defaulting to monarchy.";
		details.government = "monarchy";
	}
	// Reforms from reform_map.txt are set later, once all other aspects of a country are in place.

	if (title.first.starts_with("e_"))
		details.governmentRank = 3;
	else if (title.first.starts_with("k_"))
		details.governmentRank = 2;
	else
		details.governmentRank = 1;
}

void EU4::Country::initializeFaithAndCulture(const mappers::ReligionMapper& religionMapper,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::ProvinceMapper& provinceMapper)
{
	const auto& actualHolder = title.second->getHolder().second;
	const auto& capitalProvince = actualHolder->getCapitalProvince();

	// Rulers without a religion or culture take the one of their capital.
	auto baseReligion = actualHolder->getReligion();
	if (baseReligion.empty() && capitalProvince.second)
		baseReligion = capitalProvince.second->getReligion();
	// If we fail we'll set it later from the majority of owned provinces.
	details.religion = religionMapper.getEu4ReligionForCk2Religion(baseReligion).value_or("");

	// Change capitals for anyone not aztec. A missing capital was warned about earlier.
	if (tag != "AZT")
	{
		const auto& capitalMatch = provinceMapper.getEU4ProvinceNumbers(capitalProvince.first);
		details.capital = capitalMatch.empty() ? 0 : *capitalMatch.begin();
	}

	// Pope is special as always: he takes the culture of his capital.
	std::string baseCulture;
	const auto isPope = title.second->isThePope() || title.second->isTheFraticelliPope();
	if (!isPope)
		baseCulture = actualHolder->getCulture();
	if (baseCulture.empty() && capitalProvince.second)
		baseCulture = capitalProvince.second->getCulture();
	// If we fail we'll set it, and the tech group, later from the majority of owned provinces.
	details.primaryCulture = cultureMapper.cultureMatch(baseCulture, details.religion, details.capital, tag).value_or("");
	if (!details.primaryCulture.empty())
		if (const auto& techMatch = cultureMapper.getTechGroup(details.primaryCulture); techMatch)
			details.technologyGroup = *techMatch;
}

void EU4::Country::resetHistoryDetails()
{
	details.fixedCapital = title.first.starts_with("c_");
	// simulates merchant power of merchant republics.
	details.mercantilism = details.reforms.contains("merchants_reform") ? 25 : 0;
	details.armyProfessionalism = details.reforms.contains("monastic_order_reform") ? 0.05 : 0;

	// Unit type should automatically match tech group. religious_school can be picked by player at leisure, ditto for cults.
	details.unitType.clear();
	details.religiousSchool.clear();
	details.cults.clear();
	// We fill accepted cultures later, manually, once we can do a provincial census
	details.acceptedCultures.clear();
	// We don't do historical rivalries, friendships or national focus at this stage.
	details.historicalRivals.clear();
	details.historicalFriends.clear();
	details.nationalFocus.clear();
	// Piety is related to religious_school, which we don't set.
	details.piety = 0;
	// HRE Electorate is set later, once we can do a province/dev check.
	details.elector = false;
	if (title.second->isHREEmperor())
		details.holyRomanEmperor = true;
	if (title.second->isInHRE())
		details.inHRE = true;
	// ditto for secondary_religion and harmonized religions.
	details.secondaryReligion.clear();
	details.harmonizedReligions.clear();
	details.historicalScore = 0; // Not sure about this.
}

void EU4::Country::initializeCommons(const mappers::CultureMapper& cultureMapper, const mappers::ColorScraper& colorScraper)
{
	// We will set gfx later if primaryCulture is unavailable at this stage.
	if (!details.primaryCulture.empty())
	{
		if (const auto& gfxMatch = cultureMapper.getGFX(details.primaryCulture); gfxMatch)
			details.graphicalCulture = *gfxMatch;
		else
		{
			Log(LogLevel::Warning) << tag << ": No gfx match for: " << details.primaryCulture << "! Substituting westerngfx!";
			details.graphicalCulture = "westerngfx";
		}
	}

	if (!details.color)
	{
		if (title.second->getColor())
			details.color = title.second->getColor();
		else if (const auto& colorMatch = colorScraper.getColorForTitle(title.first); colorMatch)
			details.color = *colorMatch;
		else
			Log(LogLevel::Warning) << tag << ": No color defined for title " << title.first << "!";
	}

	// If we imported revolutionary colors, historical idea groups or units, leader, ship, army or fleet names, preferred_religion,
	// colonial_parent, special_unit_culture, all_your_core_are_belong_to_us or right_to_bear_arms we keep them, otherwise they stay blank.
	details.randomChance = false; // random chance related to RNW, so it has no effect here.
}

void EU4::Country::initializeMonarchNames()
{
	// Previous holders' names are used, women's are never picked at random. Courtiers' names are possible but unlikely.
	details.monarchNames.clear();
	for (const auto& previousHolder: title.second->getPreviousHolders() | std::views::values)
	{
		if (const auto& blockItr = details.monarchNames.find(previousHolder->getName()); blockItr != details.monarchNames.end())
			++blockItr->second.first;
		else
			details.monarchNames.emplace(previousHolder->getName(), std::pair(1, previousHolder->isFemale() ? -1 : 10));
	}
	for (const auto& [name, male]: title.second->getHolder().second->getCourtierNames())
		details.monarchNames.emplace(name, std::pair(0, male ? 0 : -1));
}

void EU4::Country::initializeMisc()
{
	const auto& actualHolder = title.second->getHolder().second;
	if (actualHolder->getWealth() > 0)
		details.addTreasury = lround(7 * log2(actualHolder->getWealth()));
	// log2 needs prestige above 100; below that the formula is at its floor of -100 anyway.
	if (actualHolder->getPrestige() > 101)
		details.addPrestige = -50 + std::max(-50, static_cast<int>(lround(15 * log2(actualHolder->getPrestige() - 100) - 50)));
	else if (actualHolder->getPrestige() > 0)
		details.addPrestige = -100;
	if (actualHolder->hasLoan())
		details.loan = true;
	if (actualHolder->hasTrait("excommunicated"))
		details.excommunicated = true;
}

namespace
{
mappers::LocBlock locBlockFromText(const std::string& text)
{
	mappers::LocBlock block;
	block.english = text;
	block.spanish = text;
	block.french = text;
	block.german = text;
	return block;
}

std::optional<mappers::LocBlock> findLocBlock(const mappers::LocalizationMapper& localizationMapper, const std::vector<std::string>& keys)
{
	for (const auto& key: keys)
		if (!key.empty())
			if (const auto& match = localizationMapper.getLocBlockForKey(key); match)
				return *match;
	return std::nullopt;
}
} // namespace

std::string EU4::Country::getHolderDynastyName() const
{
	const auto& dynasty = title.second->getHolder().second->getDynasty();
	if (!dynasty.first || !dynasty.second)
		return {};
	return dynasty.second->getName();
}

bool EU4::Country::setNameLocalization(const mappers::LocalizationMapper& localizationMapper, const mappers::DynasticNamesMapper& dynasticNamesMapper)
{
	auto nameSet = false;

	// Pope is special, as always. We'll use vanilla PAP locs.
	if (title.second->isThePope() && tag == "PAP")
		nameSet = true;
	else if (title.second->isTheFraticelliPope())
		if (const auto& match = localizationMapper.getLocBlockForKey("d_fraticelli"); match)
		{
			localizations.emplace(tag, *match);
			nameSet = true;
		}

	// Custom renamed names, then the title, its base title, and b_ for c_ titles.
	if (!nameSet && !title.second->getDisplayName().empty())
	{
		localizations.emplace(tag, locBlockFromText(title.second->getDisplayName()));
		nameSet = true;
	}
	if (!nameSet)
		if (const auto& match = findLocBlock(localizationMapper, {title.first, title.second->getBaseTitle().first, "b_" + title.first.substr(2)}); match)
		{
			localizations.emplace(tag, *match);
			nameSet = true;
		}
	// Using capital province name?
	if (!nameSet)
	{
		const auto& capitalProvince = title.second->getHolder().second->getCapitalProvince().second;
		if (capitalProvince && !capitalProvince->getName().empty())
		{
			localizations.emplace(tag, locBlockFromText(capitalProvince->getName()));
			nameSet = true;
		}
	}

	// Override for kingdoms and empires that use dynasty names.
	const auto dynastyName = getHolderDynastyName();
	if (details.government == "monarchy" && !dynastyName.empty() && dynasticNamesMapper.usesDynasticName(details.primaryCulture, title.first))
	{
		auto block = locBlockFromText(dynastyName);
		if (block.english.back() != 's')
			block.english += "s"; // Ottomans
		// Keep the canonical name for future reference (Ottoman Crimea).
		if (nameSet)
			localizations.emplace("canonical", localizations[tag]);
		localizations[tag] = block;
		details.hasDynastyName = true;
		nameSet = true;
	}

	if (!nameSet)
		Log(LogLevel::Warning) << tag << " help with localization! " << title.first;
	return nameSet;
}

bool EU4::Country::setAdjectiveLocalization(const mappers::LocalizationMapper& localizationMapper, const mappers::DynasticNamesMapper& dynasticNamesMapper)
{
	const auto adjective = tag + "_ADJ";

	// Pope is special, as always. We'll use vanilla PAP locs.
	if (title.second->isThePope())
		return true;
	if (title.second->isTheFraticelliPope())
		if (const auto& match = localizationMapper.getLocBlockForKey("d_fraticelli_adj"); match)
		{
			localizations.emplace(adjective, *match);
			return true;
		}

	const auto dynastyName = getHolderDynastyName();
	if (!dynastyName.empty() && dynasticNamesMapper.usesDynasticAdjective(details.primaryCulture, title.first))
	{
		mappers::LocBlock block;
		block.english = dynastyName; // Ottoman Africa
		block.spanish = "de los " + dynastyName;
		block.french = "des " + dynastyName;
		block.german = dynastyName + "-";
		localizations.emplace(adjective, block);
		return true;
	}

	if (!title.second->getDisplayName().empty())
	{
		const auto& name = title.second->getDisplayName();
		mappers::LocBlock block;
		block.english = name + "'s"; // singular Nordarike's Africa
		block.spanish = "de " + name;
		block.french = "de " + name;
		block.german = name + "s";
		localizations.emplace(adjective, block);
		return true;
	}

	// The title, its base title, the base title of that, then c_ and d_ namesakes.
	std::vector<std::string> keys = {title.first + "_adj"};
	if (const auto& baseTitle = title.second->getBaseTitle(); !baseTitle.first.empty())
	{
		keys.emplace_back(baseTitle.first + "_adj");
		if (baseTitle.second && !baseTitle.second->getBaseTitle().first.empty())
			keys.emplace_back(baseTitle.second->getBaseTitle().first + "_adj");
	}
	keys.emplace_back("c_" + title.first.substr(2) + "_adj");
	keys.emplace_back("d_" + title.first.substr(2) + "_adj");
	if (const auto& match = findLocBlock(localizationMapper, keys); match)
	{
		localizations.emplace(adjective, *match);
		return true;
	}

	Log(LogLevel::Warning) << tag << " help with localization for adjective! " << title.first << "_adj?";
	return false;
}

void EU4::Country::setIdeaLocalizations()
{
	const auto& adjectiveItr = localizations.find(tag + "_ADJ");
	if (adjectiveItr == localizations.end() || adjectiveItr->second.english.empty())
		return;
	const auto adjective = adjectiveItr->second;

	mappers::LocBlock block;
	block.english = adjective.english + " Ideas"; // Roman Ideas
	block.spanish = "Ideas de " + adjective.spanish;
	block.french = "Doctrines " + adjective.french;
	block.german = adjective.german + " Ideen";
	localizations.emplace(tag + "_ideas", block);

	block.english = adjective.english + " Traditions"; // Roman Traditions
	block.spanish = "Tradiciones de " + adjective.spanish;
	block.french = "traditions " + adjective.french;
	block.german = adjective.german + " Traditionen";
	localizations.emplace(tag + "_ideas_start", block);

	block.english = adjective.english + " Ambition"; // Roman Ambition
	block.spanish = "Ambición de " + adjective.spanish;
	block.french = "ambitions " + adjective.french;
	block.german = adjective.german + " Ambitionen";
	localizations.emplace(tag + "_ideas_bonus", block);
}

void EU4::Country::setLocalizations(const mappers::LocBlock& newBlock)
{
	// Setting the name
	localizations[tag] = newBlock;
}

bool EU4::Country::verifyCapital(const mappers::ProvinceMapper& provinceMapper)
{
	// We have set a provisionary capital earlier, but now we can check if it's valid.
	if (title.first.empty())
		return false;
	if (provinces.empty())
		return false;
	if (details.capital && provinces.count(details.capital))
		return false;

	const auto& actualHolder = title.second->getHolder().second;
	const auto& capitalMatch = provinceMapper.getEU4ProvinceNumbers(actualHolder->getCapitalProvince().first);
	if (!capitalMatch.empty())
	{
		for (const auto& provinceID: capitalMatch)
		{
			if (provinces.count(provinceID))
			{
				details.capital = provinceID;
				return true;
			}
		}
	}
	// Use any other province.
	details.capital = provinces.begin()->second->getProvinceID();
	return true;
}


void EU4::Country::initializeAdvisers(const mappers::ReligionMapper& religionMapper,
	 const mappers::CultureMapper& cultureMapper,
	 Configuration::STARTDATE startDateOption,
	 const date& theConversionDate)
{
	// We're doing this one separate from initial country generation so that country's primary culture and religion may have had time to get
	// initialized.
	if (title.first.empty() || !title.second->getHolder().first)
		return; // Vanilla and the dead do not get these.
	const auto& holder = title.second->getHolder().second;
	if (!holder->getPrimaryTitle().first.empty() && title.first != holder->getPrimaryTitle().first)
		return; // PU's don't get advisors on secondary countries.

	for (const auto& adviser: holder->getAdvisers())
	{
		if (adviser.second->isSpent())
			continue;
		Character newAdviser;
		newAdviser.name = adviser.second->getName();
		if (adviser.second->getDynasty().first)
			newAdviser.name += " " + adviser.second->getDynasty().second->getName();
		if (details.capital)
			newAdviser.location = details.capital;
		if (adviser.second->getJob() == "job_spiritual")
		{
			newAdviser.type = "theologian";
			newAdviser.skill = std::min(3, std::max(1, adviser.second->getSkills().learning / 4));
		}
		else if (adviser.second->getJob() == "job_marshal")
		{
			newAdviser.type = "army_organiser";
			newAdviser.skill = std::min(3, std::max(1, adviser.second->getSkills().martial / 4));
		}
		else if (adviser.second->getJob() == "job_spymaster")
		{
			newAdviser.type = "spymaster";
			newAdviser.skill = std::min(3, std::max(1, adviser.second->getSkills().intrigue / 4));
		}
		else if (adviser.second->getJob() == "job_treasurer")
		{
			newAdviser.type = "treasurer";
			newAdviser.skill = std::min(3, std::max(1, adviser.second->getSkills().stewardship / 4));
		}
		else if (adviser.second->getJob() == "job_chancellor")
		{
			newAdviser.type = "statesman";
			newAdviser.skill = std::min(3, std::max(1, adviser.second->getSkills().diplomacy / 4));
		}
		else
		{
			Log(LogLevel::Warning) << "Unrecognized job for " << adviser.first << ": " << adviser.second->getJob();
			continue;
		}
		newAdviser.id = adviser.first;
		newAdviser.appearDate = normalizeDate(adviser.second->getBirthDate(), startDateOption, theConversionDate);
		newAdviser.appearDate.subtractYears(-30); // They are 30 years old at minimum.
		newAdviser.deathDate = newAdviser.appearDate;
		newAdviser.deathDate.subtractYears(-30); // And they retire at 60, more or less.
		newAdviser.female = adviser.second->isFemale();
		if (adviser.second->getReligion().empty())
			newAdviser.religion = details.monarch.religion; // taking a shortcut.
		else
		{
			const auto& religionMatch = religionMapper.getEu4ReligionForCk2Religion(adviser.second->getReligion());
			if (religionMatch)
				newAdviser.religion = *religionMatch;
		}
		if (newAdviser.religion.empty())
			continue;
		if (adviser.second->getCulture().empty())
			newAdviser.culture = details.monarch.culture; // taking a shortcut.
		else
		{
			const auto& cultureMatch = cultureMapper.cultureMatch(adviser.second->getCulture(), newAdviser.religion, details.capital, tag);
			if (cultureMatch)
				newAdviser.culture = *cultureMatch;
		}
		if (newAdviser.culture.empty())
			continue;
		if (newAdviser.religion == "jewish")
			newAdviser.discount = true; // Tradeoff for not being promotable.
		details.advisers.emplace_back(newAdviser);
		adviser.second->setSpent();
	}
}

void EU4::Country::initializeRulers(const mappers::ReligionMapper& religionMapper,
	 const mappers::CultureMapper& cultureMapper,
	 const mappers::RulerPersonalitiesMapper& rulerPersonalitiesMapper,
	 Configuration::STARTDATE startDateOption,
	 const date& theConversionDate)
{
	const auto& holder = title.second->getHolder().second;
	// Are we the ruler's primary title? (if he has any)
	// Potential PU's don't get monarchs. (and those apply for monarchies only)
	if (!(holder->getChangedPrimaryTitle() && title.first == holder->getChangedPrimaryTitle()->first) && !holder->getPrimaryTitle().first.empty() &&
		 title.first != holder->getPrimaryTitle().second->getTitle().first && details.government == "monarchy")
		return;

	// Determine regnalness.
	if (details.government != "republic" && !details.monarchNames.empty() && !holder->getName().empty())
	{
		auto const& theName = holder->getName();
		std::string roman;
		if (details.monarchNames.contains(theName))
		{
			auto regnal = details.monarchNames.at(theName).first;
			if (regnal > 1)
			{
				roman = cardinalToRoman(regnal);
				roman = " " + roman;
			}
		}
		details.monarch.name = holder->getName() + roman;
	}
	else
	{
		details.monarch.name = holder->getName();
	}
	if (holder->getDynasty().first)
		details.monarch.dynasty = holder->getDynasty().second->getName();
	details.monarch.adm = std::min((holder->getSkills().stewardship + holder->getSkills().learning) / 3, 6);
	details.monarch.dip = std::min((holder->getSkills().diplomacy + holder->getSkills().intrigue) / 3, 6);
	details.monarch.mil = std::min((holder->getSkills().martial + holder->getSkills().learning) / 3, 6);
	details.monarch.birthDate = normalizeDate(holder->getBirthDate(), startDateOption, theConversionDate);
	details.monarch.female = holder->isFemale();
	// religion and culture were already determining our country's primary culture and religion. If we set there, we'll copy here.
	if (!details.primaryCulture.empty())
		details.monarch.culture = details.primaryCulture;
	if (!details.religion.empty())
		details.monarch.religion = details.religion;
	details.monarch.personalities = rulerPersonalitiesMapper.evaluatePersonalities(title.second->getHolder());
	details.monarch.isSet = true;

	if (!holder->getSpouses().empty())
	{
		// What's the first spouse that's still alive?
		for (const auto& spouse: holder->getSpouses())
		{
			if (spouse.second->getDeathDate() != date("1.1.1"))
				continue; // She's dead.
			details.queen.name = spouse.second->getName();
			if (spouse.second->getDynasty().first)
				details.queen.dynasty = spouse.second->getDynasty().second->getName();
			details.queen.adm = std::min((spouse.second->getSkills().stewardship + spouse.second->getSkills().learning) / 3, 6);
			details.queen.dip = std::min((spouse.second->getSkills().diplomacy + spouse.second->getSkills().intrigue) / 3, 6);
			details.queen.mil = std::min((spouse.second->getSkills().martial + spouse.second->getSkills().learning) / 3, 6);
			details.queen.birthDate = normalizeDate(spouse.second->getBirthDate(), startDateOption, theConversionDate);
			details.queen.female = spouse.second->isFemale();
			if (spouse.second->getReligion().empty())
				details.queen.religion = details.monarch.religion; // taking a shortcut.
			else
			{
				const auto& religionMatch = religionMapper.getEu4ReligionForCk2Religion(spouse.second->getReligion());
				if (religionMatch)
					details.queen.religion = *religionMatch;
			}
			if (spouse.second->getCulture().empty())
				details.queen.culture = details.monarch.culture; // taking a shortcut.
			else
			{
				const auto& cultureMatch = cultureMapper.cultureMatch(spouse.second->getCulture(), details.queen.religion, details.capital, tag);
				if (cultureMatch)
					details.queen.culture = *cultureMatch;
			}
			details.queen.originCountry = tag;
			details.queen.deathDate = details.queen.birthDate;
			details.queen.deathDate.subtractYears(-60);
			details.queen.personalities = rulerPersonalitiesMapper.evaluatePersonalities(spouse);
			details.queen.isSet = true;
			break;
		}
	}

	if (holder->getHeir().first)
	{
		const auto& heir = holder->getHeir();
		details.heir.name = heir.second->getName();
		// We're setting future regnalness
		if (details.government != "republic" && !details.monarchNames.empty())
		{
			auto const& theName = heir.second->getName();
			std::string roman;
			const auto& nameItr = details.monarchNames.find(theName);
			if (nameItr != details.monarchNames.end())
			{
				const auto regnal = nameItr->second.first;
				if (regnal >= 1)
				{
					roman = cardinalToRoman(regnal + 1);
					roman = " " + roman;
				}
			}
			details.heir.monarchName = heir.second->getName() + roman;
		}
		if (heir.second->getDynasty().first)
			details.heir.dynasty = heir.second->getDynasty().second->getName();
		details.heir.adm = std::min((heir.second->getSkills().stewardship + heir.second->getSkills().learning) / 2, 6);
		details.heir.dip = std::min((heir.second->getSkills().diplomacy + heir.second->getSkills().intrigue) / 2, 6);
		details.heir.mil = std::min((heir.second->getSkills().martial + heir.second->getSkills().learning) / 2, 6);
		details.heir.birthDate = normalizeDate(heir.second->getBirthDate(), startDateOption, theConversionDate);
		details.heir.female = heir.second->isFemale();
		if (heir.second->getReligion().empty())
			details.heir.religion = details.monarch.religion; // taking a shortcut.
		else
		{
			const auto& religionMatch = religionMapper.getEu4ReligionForCk2Religion(heir.second->getReligion());
			if (religionMatch)
				details.heir.religion = *religionMatch;
		}
		if (heir.second->getCulture().empty())
			details.heir.culture = details.monarch.culture; // taking a shortcut.
		else
		{
			const auto& cultureMatch = cultureMapper.cultureMatch(heir.second->getCulture(), details.heir.religion, details.capital, tag);
			if (cultureMatch)
				details.heir.culture = *cultureMatch;
		}
		details.heir.deathDate = details.heir.birthDate;
		details.heir.deathDate.subtractYears(-65);
		details.heir.claim = 89; // good enough?
		details.heir.personalities = rulerPersonalitiesMapper.evaluatePersonalities(heir);
		details.heir.isSet = true;
	}

	if (conversionDate.diffInYears(details.monarch.birthDate) < 16)
	{
		details.heir = details.monarch;
		details.heir.monarchName.clear();
		details.heir.deathDate = details.heir.birthDate;
		details.heir.deathDate.subtractYears(-65);
		details.heir.claim = 89; // good enough?
		details.heir.adm = std::min(details.heir.adm + 2, 6);
		details.heir.mil = std::min(details.heir.mil + 2, 6);
		details.heir.dip = std::min(details.heir.dip + 2, 6);
		details.heir.personalities.clear();

		details.monarch.name = "(Regency Council)";
		details.monarch.regency = true;
		details.monarch.birthDate = date("1.1.1");
		details.monarch.female = false;
		details.monarch.dynasty.clear();
		details.monarch.personalities.clear();
	}
}

void EU4::Country::setPrimaryCulture(const std::string& culture)
{
	details.primaryCulture = culture;
	if (details.monarch.isSet && details.monarch.culture.empty())
		details.monarch.culture = culture;
	if (details.queen.isSet && details.queen.culture.empty())
		details.queen.culture = culture;
	if (details.heir.isSet && details.heir.culture.empty())
		details.heir.culture = culture;
}

// All cultures that make up more than 33% of a countries dev will start the game as accepted
void EU4::Country::setAcceptedCultures()
{
	std::map<std::string, int> cultureDevelopment; // culture, development
	int substantialDev = 0;
	for (const auto& province: provinces)
	{
		substantialDev += province.second->getDev();
		if (!province.second->getCulture().empty())
			cultureDevelopment[province.second->getCulture()] += province.second->getDev();
	}
	substantialDev /= 3;
	for (const auto& culture: cultureDevelopment)
	{
		if (culture.second >= substantialDev && culture.first != details.primaryCulture)
			details.acceptedCultures.insert(culture.first);
	}
}

void EU4::Country::setMajorityReligion(const std::string& religion)
{
	details.majorityReligion = religion;
}

void EU4::Country::setReligion(const std::string& religion)
{
	details.religion = religion;
	if (details.monarch.isSet && details.monarch.religion.empty())
		details.monarch.religion = religion;
	if (details.queen.isSet && details.queen.religion.empty())
		details.queen.religion = religion;
	if (details.heir.isSet && details.heir.religion.empty())
		details.heir.religion = religion;
}

int EU4::Country::getDevelopment() const
{
	auto dev = 0;
	for (const auto& province: provinces)
		dev += province.second->getDev();
	return dev;
}

void EU4::Country::annexCountry(const std::pair<std::string, std::shared_ptr<Country>>& theCountry)
{
	// Provinces
	const auto& targetProvinces = theCountry.second->getProvinces();
	for (const auto& province: targetProvinces)
	{
		// Adding, not replacing. Unless the special snowflake.
		if (tag == "PAP" || tag == "FAP")
			province.second->dropCores();
		province.second->addCore(tag);
		province.second->setOwner(tag);
		province.second->setController(tag);
		provinces.insert(province);
	}
	theCountry.second->clearProvinces();

	// relevant flags
	if (theCountry.second->isHREEmperor())
		details.holyRomanEmperor = true;
	if (theCountry.second->isHREElector())
		details.elector = true;

	// Vassals
	const auto& targetVassals = theCountry.second->getTitle().second->getGeneratedVassals();
	for (const auto& vassal: targetVassals)
	{
		vassal.second->registerGeneratedLiege(title);
		title.second->registerGeneratedVassal(vassal);
	}
	theCountry.second->getTitle().second->clearGeneratedVassals();

	// Bricking the title -> eu4tag is not necessary and not desirable. As soon as the country has 0 provinces, it's effectively dead.
}

std::string EU4::Country::findMajorityReligion() const
{
	// The religion most common in the country by development, not the religion of the country.
	std::map<std::string, int> religionDevelopment;
	int primeDev = -1;
	std::string primeReligion;
	for (const auto& province: provinces | std::views::values)
	{
		auto& development = religionDevelopment[province->getReligion()];
		development += province->getDev();
		if (development > primeDev)
		{
			primeReligion = province->getReligion();
			primeDev = development;
		}
	}
	return primeReligion;
}

mappers::ReformContext EU4::Country::buildReformContext(const std::shared_ptr<mappers::RegionMapper>& regionMapper,
	 const mappers::GroupScraper& religionGroups,
	 const mappers::GroupScraper& cultureGroups) const
{
	const auto& holder = title.second->getHolder().second;

	mappers::ReformContext context;
	context.tag = tag;
	context.title = title.first;
	context.government = details.government;
	context.sourceGovernment = holder->getGovernment();
	context.rank = details.governmentRank;
	context.laws = title.second->getLaws();
	context.laws.insert(title.second->getSuccessionLaw());
	context.laws.insert(title.second->getGenderLaw());
	context.authority = mappers::determineAuthority(context.laws);
	for (const auto& trait: holder->getTraits() | std::views::values)
		context.traits.insert(trait);

	context.religions = {details.religion};
	context.religionGroup = religionGroups.getGroup(details.religion).value_or("");
	context.reformedReligion = details.religion.ends_with("_reformed");
	context.majorityReligions = {details.majorityReligion};
	context.majorityReligionGroup = religionGroups.getGroup(details.majorityReligion).value_or("");
	context.culture = details.primaryCulture;
	context.cultureGroup = cultureGroups.getGroup(details.primaryCulture).value_or("");
	context.technologyGroup = details.technologyGroup;
	context.reforms = details.reforms;

	context.provinceCount = static_cast<int>(provinces.size());
	for (const auto& province: provinces | std::views::values)
		context.centerOfTradeLevel = std::max(context.centerOfTradeLevel, province->getCenterOfTradeLevel());
	context.hreEmperor = details.holyRomanEmperor;
	context.capitalIsIn = [regionMapper, capital = details.capital](const std::string& region) {
		return regionMapper->provinceIsInRegion(capital, region);
	};
	return context;
}

void EU4::Country::assignReforms(const mappers::ReformMapper& reformMapper,
	 const std::shared_ptr<mappers::RegionMapper>& regionMapper,
	 const mappers::GroupScraper& religionGroups,
	 const mappers::GroupScraper& cultureGroups)
{
	if (details.majorityReligion.empty() || details.majorityReligion == "noreligion")
		setMajorityReligion(findMajorityReligion());
	setAcceptedCultures();

	// Reforms from government_map.txt or for free cities are already set.
	if (!details.reforms.empty() || !title.second->getHolder().second)
		return;

	const auto& match = reformMapper.matchReform(buildReformContext(regionMapper, religionGroups, cultureGroups));
	if (!match)
	{
		Log(LogLevel::Warning) << tag << " (" << details.government << ") matched no government reform! Check reform_map.txt.";
		return;
	}

	details.reforms = {match->reform};
	if (match->government)
		details.government = *match->government;
	if (match->mercantilism)
		details.mercantilism = *match->mercantilism;
	for (const auto& culture: match->acceptedCultures)
		if (culture != details.primaryCulture)
			details.acceptedCultures.insert(culture);
}

void EU4::Country::correctRoyaltyToBuddhism()
{
	if (details.monarch.religion == "vajrayana")
		details.monarch.religion = "buddhism";
	if (details.queen.religion == "vajrayana")
		details.queen.religion = "buddhism";
	if (details.heir.religion == "vajrayana")
		details.heir.religion = "buddhism";
	for (auto& adviser: details.advisers)
		if (adviser.religion == "vajrayana")
			adviser.religion = "buddhism";
}

date EU4::Country::normalizeDate(const date& incomingDate, Configuration::STARTDATE startDateOption, const date& theConversionDate) const
{
	if (startDateOption == Configuration::STARTDATE::CK)
		return incomingDate;

	// for 1444 bookmark we need to adjust dates. Instead of being anal about days and months, we'll just fix the year so ages match approximately.
	const auto incomingYear = incomingDate.getYear();
	const auto yearDelta = 1444 - theConversionDate.getYear();

	return date(incomingYear + yearDelta, incomingDate.getMonth(), incomingDate.getDay());
}
