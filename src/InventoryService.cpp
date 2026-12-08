
#include "InventoryService.h"
#include "DateUtils.h"
#include <utility>
#include <limits>
#include <algorithm>

InventoryService::InventoryService(std::vector<Distribution> savedDistributions,
                                   std::vector<Donation> savedDonations)
    : distributions(std::move(savedDistributions)),
      donations(std::move(savedDonations)) {}

const std::vector<Donation>& InventoryService::getDonations() const {
    return donations;
}

const std::vector<Distribution>& InventoryService::getDistributions() const {
    return distributions;
}

std::vector<Distribution> InventoryService::getDistributionsForHousehold(
    int householdId) const {

    std::vector<Distribution> history;

    for (const Distribution& distribution : distributions) {
        if (distribution.getHouseholdId() == householdId) {
            history.push_back(distribution);
        }
    }

    // Newest distribution dates appear first.
    std::sort(
        history.begin(),
        history.end(),
        [](const Distribution& first, const Distribution& second) {
            return first.getDate() > second.getDate();
        }
    );

    return history;
}

bool InventoryService::addFoodItem(const FoodItem& item) {
    constexpr const char* whitespace = " \t\n\r\f\v";
    if (item.getId() <= 0 ||
        item.getQuantityAvailable() < 0 ||
        item.getName().find_first_not_of(whitespace) == std::string::npos ||
        item.getUnit().find_first_not_of(whitespace) == std::string::npos ||
        item.getCategory().find_first_not_of(whitespace) == std::string::npos ||
        item.getStorageLocation().find_first_not_of(whitespace) == std::string::npos ||
        !isValidCalendarDate(item.getExpirationDate())) {
        return false;
    }

    // emplace leaves an existing item alone and reports whether it inserted the new one.
    return inventory.emplace(item.getId(), item).second;
}

bool InventoryService::removeFoodItem(int foodItemId) {
    return inventory.erase(foodItemId) != 0;
}

bool InventoryService::updateMinimumStock(int foodItemId, int threshold) {
    const auto item = inventory.find(foodItemId);
    return item != inventory.end() && item->second.setMinimumStock(threshold);
}

std::vector<FoodItem> InventoryService::getLowStockItems() const {
    std::vector<FoodItem> items;
    for (const auto& [id, item] : inventory) {
        if (item.getQuantityAvailable() < item.getMinimumStock()) {
            items.push_back(item);
        }
    }
    return items;
}

bool InventoryService::addDonation(int foodItemId, int quantity,
                                   const std::string& date) {
    auto it = inventory.find(foodItemId);
    if (it == inventory.end() || quantity <= 0 || !isValidCalendarDate(date)) {
        return false;
    }
    
    // Check how many more units fit in an int before adding any stock.
    FoodItem& item = it->second;
    const int remainingSpace = std::numeric_limits<int>::max() - item.getQuantityAvailable();
    if (quantity > remainingSpace) {
        return false;
    }

    donations.push_back({foodItemId, quantity, date});
    item.addQuantity(quantity);
    return true;
}

const FoodItem* InventoryService::getFoodItem(
    int foodItemId) const {

    auto it = inventory.find(foodItemId);

    if (it == inventory.end()) {
        return nullptr;
    }

    return &(it->second);
}

std::vector<FoodItem> InventoryService::getInventoryItems() const {
    // Copy each item in ID order so the menu gets a snapshot of current stock.
    std::vector<FoodItem> items;
    for (const auto& entry : inventory) {
        items.push_back(entry.second);
    }
    return items;
}

int InventoryService::getDistributionCount() const {
    return static_cast<int>(distributions.size());
}

bool InventoryService::processDistribution(
    const Distribution& distribution,
    const std::string& currentDate,
    std::string& errorMessage) {

    const auto& requestedItems = distribution.getItems();

    if (requestedItems.empty()) {
        errorMessage = "Distribution contains no items.";
        return false;
    }

    // Reject invalid dates before updating stock or recording the distribution.
    if (!isValidCalendarDate(distribution.getDate())) {
        errorMessage = "Distribution date must be a valid date in YYYY-MM-DD format.";
        return false;
    }

    
    for (const auto& request : requestedItems) {
        int foodItemId = request.first;
        int quantity = request.second;

        auto it = inventory.find(foodItemId);

        if (it == inventory.end()) {
            errorMessage = "Food item does not exist.";
            return false;
        }

        const FoodItem& food = it->second;

        if (quantity <= 0) {
            errorMessage = "Quantity must be positive.";
            return false;
        }

        if (food.getExpirationDate() < currentDate) {
            errorMessage = "Food item has expired.";
            return false;
        }

        if (food.getQuantityAvailable() < quantity) {
            errorMessage = "Insufficient inventory.";
            return false;
        }
    }

    // Save each name and unit now. The item ID may later belong to another item.
    Distribution recorded = distribution;

    for (const auto& request : requestedItems) {
        int foodItemId = request.first;
        int quantity = request.second;

        FoodItem& food = inventory.at(foodItemId);
        food.reduceQuantity(quantity);
        recorded.setItemDetails(foodItemId, food.getName(), food.getUnit());
    }

    // Records only successful distributions.
    distributions.push_back(recorded);

    errorMessage = "Distribution completed successfully.";
    return true;
}

std::vector<FoodItem> InventoryService::getItemsNearingExpiration(
    const std::string& currentDate
) const {
    std::vector<FoodItem> results;

    const std::string sevenDaysLater =
        getDateSevenDaysLater(currentDate);

    if (sevenDaysLater.empty()) {
        return results;
    }

    for (const auto& entry : inventory) {
        const FoodItem& item = entry.second;
        const std::string expirationDate = item.getExpirationDate();

        if (item.getQuantityAvailable() > 0 &&
            expirationDate >= currentDate &&
            expirationDate <= sevenDaysLater) {
            results.push_back(item);
        }
    }

    std::sort(
        results.begin(),
        results.end(),
        [](const FoodItem& first, const FoodItem& second) {
            return first.getExpirationDate() <
                   second.getExpirationDate();
        }
    );

    return results;
}