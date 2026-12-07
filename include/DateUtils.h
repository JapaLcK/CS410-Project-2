#ifndef DATE_UTILS_H
#define DATE_UTILS_H

#include <string>

bool isValidCalendarDate(const std::string& date);

std::string getDateSevenDaysLater(const std::string& date);

#endif