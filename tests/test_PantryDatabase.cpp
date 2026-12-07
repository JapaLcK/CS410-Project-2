#include <cstdio>

#include <gtest/gtest.h>

#include "PantryDatabase.h"

TEST(PantryDatabaseTest, HouseholdDistributionHistorySurvivesRestart) {
    const char* path = "household_history_test.sqlite3";
    std::remove(path);

    // First application session: create and save a distribution.
    {
        PantryDatabase database(path);
        InventoryService service = database.load();

        ASSERT_TRUE(service.addFoodItem(
            FoodItem(101, "Canned Soup", 10, "2028-12-31",
                     "cans", "Canned goods", "Shelf A")));

        Distribution distribution(55, 10, "2026-12-06");
        ASSERT_TRUE(distribution.addItem(101, 3));

        std::string error;

        ASSERT_TRUE(service.processDistribution(
            distribution, "2026-12-06", error));

        database.save(service);
    }

    // Second application session: load the saved database.
    {
        PantryDatabase database(path);
        InventoryService service = database.load();

        const auto history =
            service.getDistributionsForHousehold(55);

        ASSERT_EQ(history.size(), 1u);
        EXPECT_EQ(history[0].getDate(), "2026-12-06");
        EXPECT_EQ(history[0].getHouseholdId(), 55);
        EXPECT_EQ(history[0].getItemQuantity(101), 3);
    }

    std::remove(path);
}