
#ifndef FOOD_ITEM_H
#define FOOD_ITEM_H

#include <string>

class FoodItem {
private:
    int id;
    std::string name;
    int quantityAvailable;
    std::string expirationDate;
    std::string unit;
    std::string category;
    std::string storageLocation;
    int minimumStock = 0;

public:
    FoodItem(int id, std::string name, int quantityAvailable,
             std::string expirationDate, std::string unit,
             std::string category, std::string storageLocation);

    int getId() const;
    std::string getName() const;
    int getQuantityAvailable() const;
    std::string getExpirationDate() const;

    const std::string& getUnit() const;
    const std::string& getCategory() const;
    const std::string& getStorageLocation() const;
    int getMinimumStock() const;
    bool setMinimumStock(int threshold);

    bool reduceQuantity(int quantity);
    void addQuantity(int quantity);
};

#endif
