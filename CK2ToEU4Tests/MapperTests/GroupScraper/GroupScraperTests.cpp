#include "../../CK2ToEU4/Source/Mappers/GroupScraper/GroupScraper.h"
#include "gtest/gtest.h"
#include <sstream>

TEST(Mappers_GroupScraperTests, unknownMemberHasNoGroup)
{
	std::stringstream input;
	const mappers::GroupScraper scraper(input);

	EXPECT_FALSE(scraper.getGroup("catholic"));
}

TEST(Mappers_GroupScraperTests, religionsKnowTheirGroup)
{
	std::stringstream input;
	input << "christian = {\n";
	input << "	defender_of_faith = yes\n";
	input << "	catholic = { color = { 204 204 0 } }\n";
	input << "	orthodox = { color = { 230 140 30 } }\n";
	input << "}\n";
	input << "muslim = {\n";
	input << "	sunni = { color = { 0 153 0 } }\n";
	input << "}\n";
	const mappers::GroupScraper scraper(input);

	EXPECT_EQ("christian", scraper.getGroup("catholic"));
	EXPECT_EQ("christian", scraper.getGroup("orthodox"));
	EXPECT_EQ("muslim", scraper.getGroup("sunni"));
	EXPECT_FALSE(scraper.getGroup("defender_of_faith")); // a setting, not a religion
}

TEST(Mappers_GroupScraperTests, culturesKnowTheirGroup)
{
	std::stringstream input;
	input << "latin = {\n";
	input << "	graphical_culture = westerngfx\n";
	input << "	lombard = { primary = MLO male_names = { Ambrogio } }\n";
	input << "	tuscan = { primary = TUS }\n";
	input << "}\n";
	const mappers::GroupScraper scraper(input);

	EXPECT_EQ("latin", scraper.getGroup("lombard"));
	EXPECT_EQ("latin", scraper.getGroup("tuscan"));
	EXPECT_FALSE(scraper.getGroup("graphical_culture"));
}

TEST(Mappers_GroupScraperTests, laterDefinitionWins)
{
	std::stringstream input;
	input << "byzantine = { greek = { primary = BYZ } }\n";
	input << "hellenic = { greek = { primary = BYZ } }\n";
	const mappers::GroupScraper scraper(input);

	EXPECT_EQ("hellenic", scraper.getGroup("greek"));
}
