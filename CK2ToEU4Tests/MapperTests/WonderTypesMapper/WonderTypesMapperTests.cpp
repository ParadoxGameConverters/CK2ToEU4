#include "../../CK2ToEU4/Source/Mappers/WonderTypesMapper/WonderTypesMapper.h"
#include "gtest/gtest.h"
#include <sstream>

namespace
{
std::stringstream sampleInput()
{
	std::stringstream input;
	input << "premade = { wonder_pyramid_giza wonder_apostolic_palace }\n";
	input << "link = { type = wonder_cathedral upgrade = generic_religious_upgrade name = \"$PROVINCE$ Cathedral\" }\n";
	input << "link = { type = wonder_statue_ruler upgrade = generic_statue_upgrade name = \"Great Statue of $PROVINCE$\" builder_name = \"$BUILDER$ of "
				"$REALM$\" }\n";
	return input;
}
} // namespace

TEST(Mappers_WonderTypesMapperTests, premadeWondersAreRecognized)
{
	auto input = sampleInput();
	const mappers::WonderTypesMapper mapper(input);

	EXPECT_TRUE(mapper.isPremade("wonder_pyramid_giza"));
	EXPECT_TRUE(mapper.isPremade("wonder_apostolic_palace"));
	EXPECT_FALSE(mapper.isPremade("wonder_cathedral"));
}

TEST(Mappers_WonderTypesMapperTests, unknownTypeGivesNothing)
{
	auto input = sampleInput();
	const mappers::WonderTypesMapper mapper(input);

	EXPECT_FALSE(mapper.getWonderType("wonder_spaceport"));
}

TEST(Mappers_WonderTypesMapperTests, wonderTypeCarriesUpgradeAndNames)
{
	auto input = sampleInput();
	const mappers::WonderTypesMapper mapper(input);

	const auto& statue = mapper.getWonderType("wonder_statue_ruler");
	ASSERT_TRUE(statue);
	EXPECT_EQ("generic_statue_upgrade", statue->getUpgrade());
	EXPECT_EQ("Great Statue of $PROVINCE$", statue->getName());
	EXPECT_EQ("$BUILDER$ of $REALM$", statue->getBuilderName());

	const auto& cathedral = mapper.getWonderType("wonder_cathedral");
	ASSERT_TRUE(cathedral);
	EXPECT_TRUE(cathedral->getBuilderName().empty());
}

TEST(Mappers_WonderTypesMapperTests, namePlaceholdersAreFilled)
{
	EXPECT_EQ("Paris Cathedral", mappers::fillWonderName("$PROVINCE$ Cathedral", "Paris", "Louis", "France"));
	EXPECT_EQ("Louis of France", mappers::fillWonderName("$BUILDER$ of $REALM$", "Paris", "Louis", "France"));
	EXPECT_EQ("Paris and Paris", mappers::fillWonderName("$PROVINCE$ and $PROVINCE$", "Paris", "", ""));
}
