#ifndef DISTRIBUTION_H
#define DISTRIBUTION_H
#include <string>
#include <unordered_map>
// family received such foods, in such quantity,
// on a certain date, by an staff member.

// Name and unit of a food item at the time it was distributed.
struct DistributedItemDetails {
    std::string name;
    std::string unit;
};

class Distribution
{
    private:
        int householdId;
        int staffId;
        std::string date;
        std::unordered_map<int, int> items;
        std::unordered_map<int, DistributedItemDetails> itemDetails;
    
    public:
        Distribution(int householdId, int staffId, std::string date);
        bool addItem(int foodItemId, int quantity); 
        int getHouseholdId() const;
        int getStaffId() const;
        std::string getDate() const; 
        int getItemQuantity(int foodItemId) const;
        const std::unordered_map<int, int>& getItems() const;

        void setItemDetails(int foodItemId, const std::string& name,
                            const std::string& unit);

        // Returns nullptr if no details were saved for this item.
        const DistributedItemDetails* getItemDetails(int foodItemId) const;
    
     
    
    

};

#endif
