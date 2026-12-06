
#include "FoodItem.h"

#include <utility>

FoodItem::FoodItem(int id, std::string name, int quantityAvailable,
                   std::string expirationDate, std::string unit,
                   std::string category, std::string storageLocation)
    : id(id), name(std::move(name)), quantityAvailable(quantityAvailable),
      expirationDate(std::move(expirationDate)), unit(std::move(unit)),
      category(std::move(category)), storageLocation(std::move(storageLocation)) {}

int FoodItem::getId() const {
    return id;
}

std::string FoodItem::getName() const {
    return name;
}

int FoodItem::getQuantityAvailable() const {
    return quantityAvailable;
}

std::string FoodItem::getExpirationDate() const {
    return expirationDate;
}

const std::string& FoodItem::getUnit() const {
    return unit;
}

const std::string& FoodItem::getCategory() const {
    return category;
}

const std::string& FoodItem::getStorageLocation() const {
    return storageLocation;
}

bool FoodItem::reduceQuantity(int quantity) {
    if (quantity <= 0 || quantity > quantityAvailable) {
        return false;
    }

    quantityAvailable -= quantity;
    return true;
}

void FoodItem::addQuantity(int quantity) {
    if (quantity > 0) {
        quantityAvailable += quantity;
    }
}
