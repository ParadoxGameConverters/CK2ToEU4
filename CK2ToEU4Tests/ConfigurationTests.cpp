#include "../CK2ToEU4/Source/Configuration/Configuration.h"
#include "gtest/gtest.h"
#include <gmock/gmock-matchers.h>
using testing::UnorderedElementsAre;

TEST(CK2ToEU4_ConfigurationTests, EU4PathDefaultsBlank)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getEU4Path(), "");
}

TEST(CK2ToEU4_ConfigurationTests, EU4PathCanBeSet)
{
	std::stringstream input;
	input << "EU4directory = \"C:\\EU4Path\"";
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getEU4Path(), "C:\\EU4Path");
}

TEST(CK2ToEU4_ConfigurationTests, CK2PathDefaultsBlank)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getCK2Path(), "");
}

TEST(CK2ToEU4_ConfigurationTests, CK2PathCanBeSet)
{
	std::stringstream input;
	input << "CK2directory = \"C:\\CK2Path\"";
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getCK2Path(), "C:\\CK2Path");
}

TEST(CK2ToEU4_ConfigurationTests, CK2DocsPathDefaultsBlank)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getCK2DocsPath(), "");
}

TEST(CK2ToEU4_ConfigurationTests, CK2DocsPathCanBeSet)
{
	std::stringstream input;
	input << "CK2DocDirectory = \"C:\\CK2DocsPath\"";
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getCK2DocsPath(), "C:\\CK2DocsPath");
}

TEST(CK2ToEU4_ConfigurationTests, SaveGamePathDefaultsBlank)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getSaveGamePath(), "");
}

TEST(CK2ToEU4_ConfigurationTests, SaveGamePathCanBeSet)
{
	std::stringstream input;
	input << "SaveGame = \"C:\\CK2Path\\save games\\autosave.ck2\"";
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getSaveGamePath(), "C:\\CK2Path\\save games\\autosave.ck2");
}

TEST(CK2ToEU4_ConfigurationTests, SaveGamePathWithCyrillicIsReadAsUTF8)
{
	std::stringstream input;
	input << "SaveGame = \"C:\\Users\\\xD0\xA4\xD1\x91\xD0\xB4\xD0\xBE\xD1\x80\\save games\\test.ck2\""; // Фёдор
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getSaveGamePath(), std::filesystem::path(u8"C:\\Users\\\u0424\u0451\u0434\u043E\u0440\\save games\\test.ck2"));
}

TEST(CK2ToEU4_ConfigurationTests, OutputNameDefaultsToSaveGameWithNoOutputName)
{
	std::stringstream input;
#ifdef _MSC_BUILD
	input << "SaveGame = \"C:\\CK2Path\\save games\\autosave.ck2\"";
#else
	input << "SaveGame = \"/CK2Path/save games/autosave.ck2\"";
#endif

	const Configuration testConfiguration(input);
	EXPECT_EQ(testConfiguration.getOutputName(), "autosave");
}

TEST(CK2ToEU4_ConfigurationTests, OutputNameResistantToMixedSlashes)
{
	std::stringstream input;
#ifdef _MSC_BUILD
	input << "SaveGame = \"C:\\CK2Path/save games/autosave.ck2\"";
#else
	input << "SaveGame = \"/CK2Path/save games/autosave.ck2\""; // Not testing on linux where backslash is legitimate filename character.
#endif
	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getOutputName(), "autosave");
}

TEST(CK2ToEU4_ConfigurationTests, OutputNameReplacesSpacesAndMinuses)
{
	std::stringstream input;
#ifdef _MSC_BUILD
	input << "SaveGame = \"C:\\CK2Path\\save games\\autosav - - . second e.ck2\"";
#else
	input << "SaveGame = \"/CK2Path/save games/autosav - - . second e.ck2\"";
#endif

	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getOutputName(), "autosav_____._second_e");
}

TEST(CK2ToEU4_ConfigurationTests, OutputNameDefaultsToSaveGame)
{
	std::stringstream input;
	input << "output_name = \"\"\n";
#ifdef _MSC_BUILD
	input << "SaveGame = \"C:\\CK2Path\\save games\\autosave.ck2\"";
#else
	input << "SaveGame = \"/CK2Path/save games/autosave.ck2\"";
#endif

	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getOutputName().string(), "autosave");
}

TEST(CK2ToEU4_ConfigurationTests, OutputNameCanBeSet)
{
	std::stringstream input;
	input << "output_name = \"override\"\n";
	input << "SaveGame = \"C:\\CK2Path\\save games\\autosave.ck2\"";

	const Configuration testConfiguration(input);

	EXPECT_EQ(testConfiguration.getOutputName(), "override");
}

TEST(CK2ToEU4_ConfigurationTests, ModFileNamesDefaultToEmpty)
{
	std::stringstream input("");
	const Configuration testConfiguration(input);

	EXPECT_TRUE(testConfiguration.getMods().empty());
}

TEST(CK2ToEU4_ConfigurationTests, ModFileNamesCanBeLoaded)
{
	std::stringstream input;
	input << "selectedMods = {\n";
	input << "\t\"modfilename1.mod\"\n";
	input << "\t\"oddlyshaped.mod.mod.mod.mod\"\n";
	input << "\t\"mod with spaces.mod\"\n";
	input << "}";
	const Configuration testConfiguration(input);

	EXPECT_THAT(testConfiguration.getMods(),
		 UnorderedElementsAre(Mod("", "modfilename1.mod"), Mod("", "oddlyshaped.mod.mod.mod.mod"), Mod("", "mod with spaces.mod")));
}
