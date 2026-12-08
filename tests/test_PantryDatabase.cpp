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

TEST(PantryDatabaseTest, ReusedItemIdKeepsOriginalHistoryDetails) {
    const char* path = "reused_item_id_test.sqlite3";
    std::remove(path);

    // Distribute beans, remove them, and add milk with the same ID.
    {
        PantryDatabase database(path);
        InventoryService service = database.load();

        Distribution distribution(55, 10, "2026-12-06");
        ASSERT_TRUE(distribution.addItem(3, 5));

        std::string error;
        ASSERT_TRUE(service.processDistribution(
            distribution, "2026-12-06", error));

        ASSERT_TRUE(service.removeFoodItem(3));
        ASSERT_TRUE(service.addFoodItem(
            FoodItem(3, "Milk", 10, "2028-12-31",
                     "cartons", "Dairy", "Fridge")));

        database.save(service);
    }

    // The old entry must still describe beans after a restart.
    {
        PantryDatabase database(path);
        InventoryService service = database.load();

        const auto history = service.getDistributionsForHousehold(55);
        ASSERT_EQ(history.size(), 1u);

        const auto* details = history[0].getItemDetails(3);
        ASSERT_NE(details, nullptr);
        EXPECT_EQ(details->name, "Beans");
        EXPECT_EQ(details->unit, "cans");
        EXPECT_EQ(history[0].getItemQuantity(3), 5);
    }

    std::remove(path);
}

TEST(PantryDatabaseTest, UpgradesVersionThreeDistributionHistory) {
    const char* path = "version_three_test.sqlite3";
    std::remove(path);

    // Item 1 is still in the inventory. Item 9 was already removed.
    sqlite3* old = nullptr;
    ASSERT_EQ(sqlite3_open(path, &old), SQLITE_OK);
    const int created = sqlite3_exec(old, R"sql(
        CREATE TABLE inventory (
            id INTEGER PRIMARY KEY, name TEXT NOT NULL, quantity INTEGER NOT NULL,
            expiration_date TEXT NOT NULL, unit TEXT NOT NULL, category TEXT NOT NULL,
            storage_location TEXT NOT NULL, minimum_stock INTEGER NOT NULL
        );
        CREATE TABLE distributions (
            id INTEGER PRIMARY KEY, household_id INTEGER NOT NULL,
            staff_id INTEGER NOT NULL, date TEXT NOT NULL
        );
        CREATE TABLE distribution_items (
            distribution_id INTEGER NOT NULL, food_item_id INTEGER NOT NULL,
            quantity INTEGER NOT NULL, PRIMARY KEY (distribution_id, food_item_id)
        );
        INSERT INTO inventory VALUES
            (1, 'Rice', 40, '2028-12-31', 'bags', 'Grains', 'Dry storage', 0);
        INSERT INTO distributions VALUES (1, 55, 10, '2026-12-06');
        INSERT INTO distribution_items VALUES (1, 1, 10), (1, 9, 2);
        PRAGMA user_version = 3;
    )sql", nullptr, nullptr, nullptr);
    sqlite3_close(old);
    ASSERT_EQ(created, SQLITE_OK);

    {
        PantryDatabase database(path);
        InventoryService service = database.load();

        const auto history = service.getDistributionsForHousehold(55);
        ASSERT_EQ(history.size(), 1u);

        const auto* details = history[0].getItemDetails(1);
        ASSERT_NE(details, nullptr);
        EXPECT_EQ(details->name, "Rice");
        EXPECT_EQ(details->unit, "bags");

        EXPECT_EQ(history[0].getItemDetails(9), nullptr);
        EXPECT_EQ(history[0].getItemQuantity(9), 2);

        database.save(service);
    }

    std::remove(path);
}
