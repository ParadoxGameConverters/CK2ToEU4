#include "Provinces.h"
#include "../../Mappers/WonderTypesMapper/WonderTypesMapper.h"
#include "../Titles/Title.h"
#include "CommonRegexes.h"
#include "Log.h"
#include "OSCompatibilityLayer.h"
#include "ParserHelpers.h"
#include "Province.h"

CK2::Provinces::Provinces(std::istream& theStream)
{
	registerKeys();
	parseStream(theStream);
	clearRegisteredKeywords();
}

void CK2::Provinces::registerKeys()
{
	registerRegex(R"(\d+)", [this](const std::string& provID, std::istream& theStream) {
		auto newProvince = std::make_shared<Province>(theStream, std::stoi(provID));
		provinces.insert(std::pair(newProvince->getID(), newProvince));
	});
	registerRegex(commonItems::catchallRegex, commonItems::ignoreItem);
}

void CK2::Provinces::linkPrimarySettlements()
{
	auto counter = 0;
	for (const auto& province: provinces)
	{
		if (province.second->getPrimarySettlement().first == "---" || province.second->getPrimarySettlement().first.empty())
		{
			province.second->discardPrimarySettlement();
		}
		else
		{
			const auto& baronies = province.second->getBaronies();
			const auto& baronyItr = baronies.find(province.second->getPrimarySettlement().first);
			if (baronyItr != baronies.end())
			{
				province.second->setPrimarySettlement(baronyItr->second);
				counter++;
			}
			else
			{
				Log(LogLevel::Warning) << "Primary barony ID: " << province.second->getPrimarySettlement().first << " is not in the province: " << province.first
											  << " !";
			}
		}
	}
	Log(LogLevel::Info) << "<> " << counter << " primary baronies linked.";
}

void CK2::Provinces::linkWonders(const Wonders& wonders) // No Leviathan DLC
{
	auto counter = 0;
	for (const auto& wonder: wonders.getWonders())
	{
		if (wonder.second && !wonder.second->isTransferrable())
			continue;
		const auto& provinceItr = provinces.find(wonder.second->getProvinceID());
		if (provinceItr == provinces.end())
		{
			Log(LogLevel::Warning) << "Wonder " << wonder.first << " is in province " << wonder.second->getProvinceID() << " which doesn't exist?";
			continue;
		}
		provinceItr->second->loadWonder(wonder);
		counter++;
	}
	Log(LogLevel::Info) << "<> " << counter << " active and finished wonders have been linked.";
}

namespace
{
void completeUpgrades(const mappers::WonderTypesMapper& wonderTypesMapper, const std::shared_ptr<CK2::Wonder>& wonder)
{
	// Unfinished wonders get generic upgrades up to the third.
	const auto& wonderType = wonderTypesMapper.getWonderType(wonder->getType());
	if (!wonderType || wonderType->getUpgrade().empty() || wonder->getUpgrades().size() >= 4)
		return;
	if (wonder->getUpgrades().size() < 2)
		wonder->addUpgrade(wonderType->getUpgrade() + "_1");
	if (wonder->getUpgrades().size() < 3)
		wonder->addUpgrade(wonderType->getUpgrade() + "_2");
	wonder->addUpgrade(wonderType->getUpgrade() + "_3");
}

std::string nameWonder(const mappers::WonderTypesMapper& wonderTypesMapper,
	 const CK2::Wonder& wonder,
	 const std::string& provinceName,
	 const std::shared_ptr<CK2::Character>& builder)
{
	const auto& wonderType = wonderTypesMapper.getWonderType(wonder.getType());
	if (!wonderType)
		return "Grand Monument at " + provinceName;

	if (builder && !builder->getName().empty() && !wonderType->getBuilderName().empty())
	{
		auto realmName = provinceName;
		if (const auto& primaryTitle = builder->getPrimaryTitle().second;
			 primaryTitle && primaryTitle->getTitle().second && !primaryTitle->getTitle().second->getDisplayName().empty())
			realmName = primaryTitle->getTitle().second->getDisplayName();
		return mappers::fillWonderName(wonderType->getBuilderName(), provinceName, builder->getName(), realmName);
	}
	return mappers::fillWonderName(wonderType->getName(), provinceName, "", provinceName);
}
} // namespace

std::set<std::string> CK2::Provinces::linkMonuments(const Wonders& wonders, const Characters& characters) // Leviathan DLC
{
	auto counter = 0;
	std::set<std::string> extantMonuments;
	const mappers::MonumentsMapper monumentsMapper;
	const mappers::WonderTypesMapper wonderTypesMapper;

	for (const auto& [wonderID, wonder]: wonders.getWonders())
	{
		if (!wonder)
			continue;

		// Premade monuments have set definitions already.
		const auto premade = wonderTypesMapper.isPremade(wonder->getType());
		if (premade)
			extantMonuments.emplace(wonder->getType());
		else
			completeUpgrades(wonderTypesMapper, wonder);

		std::shared_ptr<Character> builder;
		if (const auto& builderItr = characters.getCharacters().find(wonder->getBuilder());
			 wonder->getBuilder() > 0 && builderItr != characters.getCharacters().end() && builderItr->second)
		{
			builder = builderItr->second;
			wonder->setBuilderCulture(builder->getCulture());
			wonder->setBuilderReligion(builder->getReligion());
		}

		const auto& provinceItr = provinces.find(wonder->getProvinceID());
		if (provinceItr == provinces.end())
		{
			Log(LogLevel::Warning) << "Wonder " << wonderID << " is in province " << wonder->getProvinceID() << " which doesn't exist?";
			continue;
		}
		provinceItr->second->loadMonument(std::pair(wonderID, wonder));

		// Fixing any blank names, using province/builder name, and converting to the proper encoding.
		if (wonder->getName().empty())
			wonder->setName(nameWonder(wonderTypesMapper, *wonder, provinceItr->second->getName(), builder));
		wonder->setName(commonItems::convertWin1252ToUTF8(wonder->getName()));

		// Now we will finish building the monument
		if (!premade)
			buildMonument(monumentsMapper, wonder);
		++counter;
	}
	Log(LogLevel::Info) << "<> " << counter << " wonders have been linked.";
	return extantMonuments;
}


void CK2::Provinces::buildMonument(const mappers::MonumentsMapper& monumentsMapper, const std::shared_ptr<CK2::Wonder>& wonder)
{
	wonder->setTrueDate(wonder->getBinaryDate());

	short numOfModifiers = 0;

	// Goes through each upgrade that a wonder has and creates vectors for the bonuses, only done for up to a max of 4 bonuses.
	for (const auto& upgrade: wonder->getUpgrades())
	{
		bool addedMod = false;

		if (const auto& upgItr = monumentsMapper.getWonders().find(upgrade); upgItr == monumentsMapper.getWonders().end())
		{
			Log(LogLevel::Warning) << "Upgrade " << upgrade << " has no mapping!";
			continue;
		}

		auto monumentsMapping = monumentsMapper.getWonders().find(upgrade)->second;

		if (!wonder->hasBase() && monumentsMapping.getIsBase())
			wonder->setBase(true);
		if (monumentsMapping.getCanBeMoved())
			wonder->setCanBeMoved("yes");
		if (!monumentsMapping.getBuildTrigger().empty())
		{
			wonder->setBuildTrigger(monumentsMapping.getBuildTrigger());
			if (monumentsMapping.isOfBuilderCulture())
				wonder->setBuildTrigger(
					 wonder->getBuildTrigger() + "AND = {\n\t\t\t\tculture = " + wonder->getBuilderCulture() + "\n\t\t\t\thas_owner_culture = yes\n\t\t\t}\n\t\t");
			if (monumentsMapping.isOfBuilderReligion())
				wonder->setBuildTrigger(wonder->getBuildTrigger() + "AND = {\n\t\t\t\treligion = " + wonder->getBuilderReligion() +
												"\n\t\t\t\thas_owner_religion = yes\n\t\t\t}\n\t\t");
		}

		for (const auto& mod: monumentsMapping.getProvinceModifiers())
		{
			if (!wonder->getProvinceModifiers().contains(mod.first))
			{
				wonder->addProvinceModifier(mod);
				addedMod = true;
			}
		}

		for (const auto& mod: monumentsMapping.getAreaModifiers())
		{
			if (!wonder->getAreaModifiers().contains(mod.first))
			{
				wonder->addAreaModifier(mod);
				addedMod = true;
			}
		}

		for (const auto& mod: monumentsMapping.getCountryModifiers())
		{
			if (!wonder->getCountryModifiers().contains(mod.first))
			{
				wonder->addCountryModifier(mod);
				addedMod = true;
			}
		}

		if (addedMod)
		{
			wonder->addOnUpgraded(monumentsMapping.getOnUpgraded()); // This way we will have 4 onUpgrades to match the 4 tiers
			numOfModifiers++;
		}
		if (numOfModifiers > 3)
			break;
	}
}