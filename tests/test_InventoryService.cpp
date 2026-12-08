
#include <gtest/gtest.h>

#include <limits>

#include "InventoryService.h"

TEST(InventoryServiceTest, SuccessfulDistributionUpdatesStock) {
    InventoryService service;
    service.addFoodItem(
        FoodItem(101, "Canned Soup", 10, "2026-12-31", "packages", "Shelf-stable", "Shelf A"));

    Distribution distribution(1, 2, "2026-10-27");
    distribution.addItem(101, 3);

    std::string error;
    EXPECT_TRUE(service.processDistribution(
        distribution, "2026-10-27", error));

    ASSERT_NE(service.getFoodItem(101), nullptr);
    EXPECT_EQ(service.getFoodItem(101)->getQuantityAvailable(), 7);
    EXPECT_EQ(service.getDistributionCount(), 1);
}

TEST(InventoryServiceTest, RejectsInsufficientStockWithoutChangingAnyStock) {
    InventoryService service;
    service.addFoodItem(
        FoodItem(101, "Canned Soup", 10, "2026-12-31", "packages", "Shelf-stable", "Shelf A"));
    service.addFoodItem(
        FoodItem(102, "Cereal", 3, "2026-12-31", "packages", "Shelf-stable", "Shelf A"));

    Distribution distribution(1, 2, "2026-10-27");
    distribution.addItem(101, 4);
    distribution.addItem(102, 5);

    std::string error;
    EXPECT_FALSE(service.processDistribution(
        distribution, "2026-10-27", error));

    EXPECT_EQ(service.getFoodItem(101)->getQuantityAvailable(), 10);
    EXPECT_EQ(service.getFoodItem(102)->getQuantityAvailable(), 3);
    EXPECT_EQ(service.getDistributionCount(), 0);
    EXPECT_EQ(error, "Insufficient inventory.");
}

TEST(InventoryServiceTest, RejectsExpiredFoodWithoutChangingStock) {
    InventoryService service;
    service.addFoodItem(
        FoodItem(101, "Canned Soup", 10, "2026-10-26", "packages", "Shelf-stable", "Shelf A"));
    service.addFoodItem(
        FoodItem(102, "Cereal", 8, "2026-12-31", "packages", "Shelf-stable", "Shelf A"));

    Distribution distribution(1, 2, "2026-10-27");
    distribution.addItem(101, 2);
    distribution.addItem(102, 2);

    std::string error;
    EXPECT_FALSE(service.processDistribution(
        distribution, "2026-10-27", error));

    EXPECT_EQ(service.getFoodItem(101)->getQuantityAvailable(), 10);
    EXPECT_EQ(service.getFoodItem(102)->getQuantityAvailable(), 8);
    EXPECT_EQ(service.getDistributionCount(), 0);
    EXPECT_EQ(error, "Food item has expired.");
}

TEST(InventoryServiceTest, RejectsUnknownFoodWithoutChangingStock) {
    InventoryService service;
    service.addFoodItem(
        FoodItem(101, "Canned Soup", 10, "2026-12-31", "packages", "Shelf-stable", "Shelf A"));

    Distribution distribution(1, 2, "2026-10-27");
    distribution.addItem(101, 2);
    distribution.addItem(999, 1);

    std::string error;
    EXPECT_FALSE(service.processDistribution(
        distribution, "2026-10-27", error));

    EXPECT_EQ(service.getFoodItem(101)->getQuantityAvailable(), 10);
    EXPECT_EQ(service.getDistributionCount(), 0);
    EXPECT_EQ(error, "Food item does not exist.");
}

TEST(InventoryServiceTest, AddsDonationToInventory) {
    InventoryService service;
    service.addFoodItem(
        FoodItem(101, "Canned Soup", 10, "2026-12-31", "packages", "Shelf-stable", "Shelf A"));

    EXPECT_TRUE(service.addDonation(101, 5, "2026-12-05"));
    EXPECT_EQ(service.getFoodItem(101)->getQuantityAvailable(), 15);
    ASSERT_EQ(service.getDonations().size(), 1u);
    EXPECT_EQ(service.getDonations().front().foodItemId, 101);
    EXPECT_EQ(service.getDonations().front().quantity, 5);
    EXPECT_EQ(service.getDonations().front().date, "2026-12-05");
}

TEST(InventoryServiceTest, DonationThenDistributionUpdatesFinalStock) {
    InventoryService service;

    // Start with 10 cans of soup.
    ASSERT_TRUE(service.addFoodItem(
        FoodItem(101, "Canned Soup", 10, "2026-12-31",
                 "cans", "Canned goods", "Shelf A")));

    // Receive a donation of 5 cans.
    ASSERT_TRUE(service.addDonation(101, 5, "2026-10-27"));
    EXPECT_EQ(service.getFoodItem(101)->getQuantityAvailable(), 15);

    // Distribute 8 cans.
    Distribution distribution(1, 2, "2026-10-27");
    ASSERT_TRUE(distribution.addItem(101, 8));

    std::string error;
    ASSERT_TRUE(service.processDistribution(
        distribution, "2026-10-27", error));

    // Verify the final inventory and distribution record.
    EXPECT_EQ(service.getFoodItem(101)->getQuantityAvailable(), 7);
    EXPECT_EQ(service.getDistributionCount(), 1);
    EXPECT_EQ(error, "Distribution completed successfully.");
}

TEST(InventoryServiceTest, RejectsInvalidDistributionDatesWithoutChangingStock) {
    // Cover an impossible day, a missing leading zero, and a non-leap century year.
    for (const char* date : {"2026-02-30", "2026-2-03", "1900-02-29"}) {
        // Show which input caused the failure if an assertion fails.
        SCOPED_TRACE(date);

        // Start each case with 10 units of unexpired rice.
        InventoryService service;
        ASSERT_TRUE(service.addFoodItem(FoodItem(1, "Rice", 10, "2029-12-31", "packages", "Shelf-stable", "Shelf A")));

        // Request 3 units so the date is the only invalid part of the request.
        Distribution distribution(1, 2, date);
        ASSERT_TRUE(distribution.addItem(1, 3));

        // Verify that the service rejects the request and explains why.
        std::string message;
        EXPECT_FALSE(service.processDistribution(distribution, "2028-03-01", message));
        EXPECT_EQ(message, "Distribution date must be a valid date in YYYY-MM-DD format.");

        // A rejected request must leave the stock and distribution records intact.
        EXPECT_EQ(service.getFoodItem(1)->getQuantityAvailable(), 10);
        EXPECT_EQ(service.getDistributionCount(), 0);
    }
}

TEST(InventoryServiceTest, AcceptsDistributionOnLeapDay) {
    // Start with 10 units of unexpired rice.
    InventoryService service;
    ASSERT_TRUE(service.addFoodItem(FoodItem(1, "Rice", 10, "2029-12-31", "packages", "Shelf-stable", "Shelf A")));

    // February 29 exists in 2028. Request 3 units on that date.
    Distribution distribution(1, 2, "2028-02-29");
    ASSERT_TRUE(distribution.addItem(1, 3));

    // Verify that the request succeeds, deducts the stock, and creates one record.
    std::string message;
    EXPECT_TRUE(service.processDistribution(distribution, "2028-03-01", message));
    EXPECT_EQ(service.getFoodItem(1)->getQuantityAvailable(), 7);
    EXPECT_EQ(service.getDistributionCount(), 1);
}

TEST(InventoryServiceTest, AddsFoodItemAndRejectsDuplicateId) {
    InventoryService service;
    // A new item can start at zero stock and have a leap-day expiration date.
    ASSERT_TRUE(service.addFoodItem(FoodItem(101, "Canned Soup", 0, "2028-02-29", "packages", "Shelf-stable", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(FoodItem(101, "Cereal", 20, "2029-12-31", "packages", "Shelf-stable", "Shelf A")));

    // The rejected duplicate must leave the original item in place.
    const FoodItem* item = service.getFoodItem(101);
    ASSERT_NE(item, nullptr);
    EXPECT_EQ(item->getName(), "Canned Soup");
    EXPECT_EQ(item->getQuantityAvailable(), 0);
    EXPECT_EQ(item->getExpirationDate(), "2028-02-29");
}

TEST(InventoryServiceTest, RejectsInvalidFoodItems) {
    InventoryService service;

    // Try invalid IDs, quantities, names, and dates.
    EXPECT_FALSE(service.addFoodItem(FoodItem(0, "Soup", 10, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(FoodItem(-1, "Soup", 10, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(FoodItem(101, "Soup", -1, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(FoodItem(101, "", 10, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(FoodItem(101, " \t", 10, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(FoodItem(101, "Soup", 10, "2028-2-29", "packages", "Shelf-stable", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(FoodItem(101, "Soup", 10, "2027-02-29", "packages", "Shelf-stable", "Shelf A")));
    EXPECT_TRUE(service.getInventoryItems().empty());
}

TEST(InventoryServiceTest, RejectsInvalidDonationsWithoutChangingStock) {
    InventoryService service;
    ASSERT_TRUE(service.addFoodItem(FoodItem(101, "Canned Soup", 10, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));

    // A donation must have a positive quantity and refer to an existing item.
    EXPECT_FALSE(service.addDonation(101, 0, "2026-12-05"));
    EXPECT_FALSE(service.addDonation(101, -1, "2026-12-05"));
    EXPECT_FALSE(service.addDonation(999, 5, "2026-12-05"));
    EXPECT_FALSE(service.addDonation(101, 5, "2026-02-30"));
    EXPECT_TRUE(service.getDonations().empty());

    EXPECT_EQ(service.getFoodItem(101)->getQuantityAvailable(), 10);
    EXPECT_EQ(service.getFoodItem(999), nullptr);

    // Stock can reach the largest int, but the next unit must be rejected.
    const int maxStock = std::numeric_limits<int>::max();
    ASSERT_TRUE(service.addFoodItem(FoodItem(102, "Cereal", maxStock - 1, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));
    ASSERT_TRUE(service.addDonation(102, 1, "2026-12-05"));
    EXPECT_FALSE(service.addDonation(102, 1, "2026-12-05"));
    EXPECT_EQ(service.getFoodItem(102)->getQuantityAvailable(), maxStock);
    EXPECT_EQ(service.getDonations().size(), 1u);
}

TEST(InventoryServiceTest, ListsAllInventoryItemsInIdOrderWithCurrentStock) {
    InventoryService service;
    EXPECT_TRUE(service.getInventoryItems().empty());
    ASSERT_TRUE(service.addFoodItem(FoodItem(102, "Cereal", 10, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));
    ASSERT_TRUE(service.addFoodItem(FoodItem(101, "Canned Soup", 0, "2028-12-31", "packages", "Shelf-stable", "Shelf A")));

    // Insertion order is 102, then 101. The list should start at 101.
    const auto beforeDonation = service.getInventoryItems();
    ASSERT_EQ(beforeDonation.size(), 2u);
    EXPECT_EQ(beforeDonation[0].getId(), 101);
    EXPECT_EQ(beforeDonation[0].getQuantityAvailable(), 0);
    EXPECT_EQ(beforeDonation[1].getId(), 102);

    // A fresh list shows the donation, and the earlier snapshot keeps its old value.
    ASSERT_TRUE(service.addDonation(101, 5, "2026-12-05"));
    const auto afterDonation = service.getInventoryItems();
    ASSERT_EQ(afterDonation.size(), 2u);
    EXPECT_EQ(afterDonation[0].getId(), 101);
    EXPECT_EQ(afterDonation[0].getQuantityAvailable(), 5);
    EXPECT_EQ(afterDonation[1].getQuantityAvailable(), 10);
    EXPECT_EQ(beforeDonation[0].getQuantityAvailable(), 0);
}

TEST(InventoryServiceTest, RequiresFoodItemDetailsAndExpirationDate) {
    InventoryService service;

    EXPECT_FALSE(service.addFoodItem(
        FoodItem(101, "Soup", 10, "2028-12-31", "", "Canned goods", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(
        FoodItem(101, "Soup", 10, "2028-12-31", "cans", " \t", "Shelf A")));
    EXPECT_FALSE(service.addFoodItem(
        FoodItem(101, "Soup", 10, "2028-12-31", "cans", "Canned goods", " ")));
    EXPECT_FALSE(service.addFoodItem(
        FoodItem(101, "Soup", 10, "", "cans", "Canned goods", "Shelf A")));
    EXPECT_TRUE(service.getInventoryItems().empty());

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(101, "Soup", 10, "2028-12-31", "cans", "Canned goods", "Shelf A")));
    const FoodItem* item = service.getFoodItem(101);
    ASSERT_NE(item, nullptr);
    EXPECT_EQ(item->getUnit(), "cans");
    EXPECT_EQ(item->getCategory(), "Canned goods");
    EXPECT_EQ(item->getStorageLocation(), "Shelf A");
}

TEST(InventoryServiceTest, NearExpirationIncludesBothDateBoundaries) {
    InventoryService service;

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(101, "Soup", 10, "2026-12-06",
                 "cans", "Canned goods", "Shelf A")));

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(102, "Beans", 5, "2026-12-13",
                 "cans", "Canned goods", "Shelf A")));

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(103, "Corn", 8, "2026-12-14",
                 "cans", "Canned goods", "Shelf A")));

    const auto items =
        service.getItemsNearingExpiration("2026-12-06");

    ASSERT_EQ(items.size(), 2u);
    EXPECT_EQ(items[0].getId(), 101);
    EXPECT_EQ(items[1].getId(), 102);
}

TEST(InventoryServiceTest, NearExpirationExcludesExpiredAndZeroStock) {
    InventoryService service;

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(101, "Soup", 10, "2026-12-05",
                 "cans", "Canned goods", "Shelf A")));

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(102, "Beans", 0, "2026-12-08",
                 "cans", "Canned goods", "Shelf A")));

    EXPECT_TRUE(
        service.getItemsNearingExpiration("2026-12-06").empty()
    );
}

TEST(InventoryServiceTest, NearExpirationSortsAndKeepsBatchesSeparate) {
    InventoryService service;

    // Lower ID expires later, so ID order is not expiration order.
    ASSERT_TRUE(service.addFoodItem(
        FoodItem(101, "Beans", 15, "2026-12-12",
                 "cans", "Canned goods", "Shelf A")));

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(102, "Beans", 5, "2026-12-07",
                 "cans", "Canned goods", "Shelf B")));

    const auto items =
        service.getItemsNearingExpiration("2026-12-06");

    ASSERT_EQ(items.size(), 2u);

    EXPECT_EQ(items[0].getId(), 102);
    EXPECT_EQ(items[0].getQuantityAvailable(), 5);
    EXPECT_EQ(items[0].getExpirationDate(), "2026-12-07");

    EXPECT_EQ(items[1].getId(), 101);
    EXPECT_EQ(items[1].getQuantityAvailable(), 15);
    EXPECT_EQ(items[1].getExpirationDate(), "2026-12-12");
}

TEST(InventoryServiceTest, NearExpirationReturnsEmptyWhenNothingQualifies) {
    InventoryService service;

    EXPECT_TRUE(
        service.getItemsNearingExpiration("2026-12-06").empty()
    );

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(101, "Rice", 20, "2027-12-31",
                 "bags", "Grains", "Shelf A")));

    EXPECT_TRUE(
        service.getItemsNearingExpiration("2026-12-06").empty()
    );
}

TEST(InventoryServiceTest, LowStockUsesStrictPerItemThresholds) {
    InventoryService service;
    for (int id = 1; id <= 4; ++id) {
        ASSERT_TRUE(service.addFoodItem(
            FoodItem(id, "Soup", id - 1, "2099-12-31", "cans", "Food", "Shelf")));
    }
    EXPECT_TRUE(service.getLowStockItems().empty());

    ASSERT_TRUE(service.updateMinimumStock(1, 1)); // Zero stock.
    ASSERT_TRUE(service.updateMinimumStock(2, 2)); // Below.
    ASSERT_TRUE(service.updateMinimumStock(3, 2)); // Equal.
    ASSERT_TRUE(service.updateMinimumStock(4, 2)); // Above.

    const auto lowStock = service.getLowStockItems();
    ASSERT_EQ(lowStock.size(), 2u);
    EXPECT_EQ(lowStock[0].getId(), 1);
    EXPECT_EQ(lowStock[1].getId(), 2);
}

TEST(InventoryServiceTest, UpdatingMinimumStockChangesEligibility) {
    InventoryService service;
    ASSERT_TRUE(service.addFoodItem(
        FoodItem(1, "Beans", 2, "2099-12-31", "cans", "Food", "Shelf")));

    ASSERT_TRUE(service.updateMinimumStock(1, 3));
    EXPECT_FALSE(service.updateMinimumStock(1, -1));
    EXPECT_FALSE(service.updateMinimumStock(2, 3));
    EXPECT_EQ(service.getFoodItem(1)->getMinimumStock(), 3);
    EXPECT_EQ(service.getLowStockItems().size(), 1u);

    ASSERT_TRUE(service.updateMinimumStock(1, 2));
    EXPECT_TRUE(service.getLowStockItems().empty());
}

TEST(InventoryServiceTest, FiltersAndSortsHouseholdDistributionHistory) {
    InventoryService service;

    ASSERT_TRUE(service.addFoodItem(
        FoodItem(101, "Soup", 50, "2028-12-31",
                 "cans", "Canned goods", "Shelf A")));

    Distribution first(1, 10, "2026-12-01");
    ASSERT_TRUE(first.addItem(101, 2));

    Distribution second(2, 20, "2026-12-06");
    ASSERT_TRUE(second.addItem(101, 3));

    Distribution third(1, 10, "2026-12-04");
    ASSERT_TRUE(third.addItem(101, 4));

    std::string error;

    ASSERT_TRUE(service.processDistribution(first, "2026-12-07", error));
    ASSERT_TRUE(service.processDistribution(second, "2026-12-07", error));
    ASSERT_TRUE(service.processDistribution(third, "2026-12-07", error));

    const auto history = service.getDistributionsForHousehold(1);

    ASSERT_EQ(history.size(), 2u);

    EXPECT_EQ(history[0].getDate(), "2026-12-04");
    EXPECT_EQ(history[1].getDate(), "2026-12-01");

    EXPECT_EQ(history[0].getHouseholdId(), 1);
    EXPECT_EQ(history[1].getHouseholdId(), 1);
}

TEST(InventoryServiceTest, ReturnsEmptyHistoryForHouseholdWithoutDistributions) {
    InventoryService service;

    EXPECT_TRUE(
        service.getDistributionsForHousehold(999).empty()
    );
}