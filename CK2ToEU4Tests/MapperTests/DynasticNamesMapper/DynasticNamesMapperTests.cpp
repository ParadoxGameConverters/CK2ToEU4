#include "../../CK2ToEU4/Source/Mappers/DynasticNamesMapper/DynasticNamesMapper.h"
#include "gtest/gtest.h"
#include <sstream>

namespace
{
std::stringstream sampleInput()
{
	std::stringstream input;
	input << "cultures = { turkish persian }\n";
	input << "excluded_titles = { e_persia k_rum }\n";
	input << "excluded_adjective_titles = { k_rum }\n";
	return input;
}
} // namespace

TEST(Mappers_DynasticNamesMapperTests, listsCanBeLoaded)
{
	auto input = sampleInput();
	const mappers::DynasticNamesMapper mapper(input);

	EXPECT_EQ(2, mapper.getCultures().size());
	EXPECT_EQ(2, mapper.getExcludedTitles().size());
	EXPECT_EQ(1, mapper.getExcludedAdjectiveTitles().size());
}

TEST(Mappers_DynasticNamesMapperTests, onlyListedCulturesUseDynasticNames)
{
	auto input = sampleInput();
	const mappers::DynasticNamesMapper mapper(input);

	EXPECT_TRUE(mapper.usesDynasticName("turkish", "k_anatolia"));
	EXPECT_FALSE(mapper.usesDynasticName("greek", "k_anatolia"));
}

TEST(Mappers_DynasticNamesMapperTests, onlyKingdomsAndEmpiresUseDynasticNames)
{
	auto input = sampleInput();
	const mappers::DynasticNamesMapper mapper(input);

	EXPECT_TRUE(mapper.usesDynasticName("turkish", "e_anatolia"));
	EXPECT_FALSE(mapper.usesDynasticName("turkish", "d_konya"));
	EXPECT_FALSE(mapper.usesDynasticAdjective("turkish", "c_konya"));
}

TEST(Mappers_DynasticNamesMapperTests, excludedTitlesKeepTheirNameAndAdjectiveSeparately)
{
	auto input = sampleInput();
	const mappers::DynasticNamesMapper mapper(input);

	// Seljuk Persia: the name stays, the adjective follows the dynasty.
	EXPECT_FALSE(mapper.usesDynasticName("persian", "e_persia"));
	EXPECT_TRUE(mapper.usesDynasticAdjective("persian", "e_persia"));

	EXPECT_FALSE(mapper.usesDynasticName("turkish", "k_rum"));
	EXPECT_FALSE(mapper.usesDynasticAdjective("turkish", "k_rum"));
}
