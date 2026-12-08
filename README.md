# Community Food Pantry Inventory and Distribution System

A CS 410 project to help pantry volunteers track donated inventory and record food distributions to households.

## Project Goals

- Record donations and keep available quantities accurate.
- Help volunteers find items by category, expiration date, and storage location.
- Record distributions while preventing quantities from falling below zero.
- Flag items that are expired, near expiration, damaged, or unavailable.
- Provide useful inventory and distribution reports for pantry staff.

## Current Status

The console application provides a menu to view inventory, add and remove food items, record donations, register distributions, view items nearing expiration, update minimum-stock thresholds, view low-stock items, and view distribution history for individual households. Users can perform multiple actions in one session and see updated
stock after each completed action.

Invalid input prompts users to try again. Enter `:cancel` at any input prompt
during an operation to discard that operation and return to the main menu.

When adding food, users must enter a unique positive ID, a nonblank name, unit,
category, and storage location, a positive starting quantity, and a valid
expiration date that is today or later. Each accepted donation adds stock to
an existing item and records its ID, quantity, and the current local date.

Distribution requests require positive household and staff IDs, a valid
calendar date, and sufficient stock of unexpired food. Repeated food item IDs
accumulate their requested quantities. `InventoryService` validates the entire
request before reducing stock or recording the distribution.

Inventory, donation, and distribution records are saved in a local SQLite database when
the application exits normally. They are loaded the next time the program starts
from the same directory.

## Initial Product-Owner Questions

1. Which details must volunteers record for each donated item or batch?
2. What rules determine which items and quantities a household may receive?
3. Which household details are necessary, and who may access them?
4. How should expired, damaged, reserved, or otherwise unavailable items be handled?
5. Which reports and alerts would be most useful to pantry staff?

## Repository Structure

- `include/` contains C++ class and utility declarations.
- `src/` contains C++ implementations and the application entry point, `main.cpp`.
- `tests/` contains automated tests.
- `.github/workflows/` contains the continuous integration configuration.
- `CMakeLists.txt` contains the build and test configuration.

## Prerequisites

- A C++17-compatible compiler.
- CMake 3.16 or newer, available in `PATH`.
- A build tool such as Make or Ninja.
- SQLite 3 development headers and library. On Ubuntu or Debian, install `libsqlite3-dev`.
- Git and internet access to download GoogleTest during the first test configuration.

## Configure and Build

Run these commands from the project root:

```bash
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

## Run the Application

On macOS or Linux, run this command from the project root after building:

```bash
./build/food_pantry
```

The application displays the following menu:

```text
Food Pantry Menu

1. View inventory
2. Add food item
3. Remove food item
4. Record donation
5. Register distribution
6. View items nearing expiration
7. Exit
8. Update minimum stock
9. View low-stock items
10. View household distribution history
Type :cancel at any prompt to return to the main menu.

Choose an option:
```

- **1. View inventory** displays food item IDs, names, quantities with units,
  categories, storage locations, and expiration dates. If every item's
  quantity is zero, it displays "No food is currently available for
  distribution." The items remain visible so staff can record donations.

- **2. Add food item** asks for a unique positive ID, name, unit, category,
  storage location, a positive starting quantity, and an expiration date
  in `YYYY-MM-DD` format.

- **3. Remove food item** asks for an existing food item ID and confirmation.
  Enter `y` to remove the item and all its remaining stock or `n` to return
  to the main menu. Earlier donation and distribution records retain
  the item ID.

- **4. Record donation** asks for an existing food item ID and a positive
  quantity to add to its stock.

- **5. Register distribution** asks for a household ID, staff ID, and
  distribution date, followed by food item IDs and quantities. After adding
  at least one item, enter `0` at the food item ID prompt to submit
  the distribution.

- **6. View items nearing expiration** displays items with stock greater
  than zero that expire between today and seven days from today, including
  both dates. Results show each item's ID, name, quantity, unit, and
  expiration date, with the earliest expiration first. Items with different
  IDs remain separate even when their names match. If nothing qualifies,
  it displays "No items are nearing expiration."

- **7. Exit** saves the current inventory and donation and distribution
  records and closes the application.

- **8. Update minimum stock** sets the alert threshold for one item ID. New
  and existing items default to zero. Enter zero to disable the alert.
- **9. View low-stock items** lists each qualifying item's ID, name, quantity,
  unit, and threshold. An item qualifies when its quantity is strictly below
  its threshold. Zero-stock items qualify when their threshold is positive.
  Items with different IDs are evaluated separately, even if their names match.
- **10. View household distribution history** asks for a positive household ID and displays all recorded distributions for that household. Results are sorted by distribution date, newest first. Each distribution displays its date, staff ID, and distributed food items with their IDs, names, quantities, and units. Names and units are saved when the distribution is recorded, so removing an item or reusing its ID does not change past entries. For older records whose item was already removed, the ID and quantity are displayed with the message "Item removed; details unavailable." If the household has no recorded distributions, the application displays a message indicating that no history was found.

### Cancel an Operation

Enter `:cancel` at any input prompt during an operation to return to the main
menu. For example, if you enter `:cancel` after adding items to a draft
distribution, the draft is discarded and the stock stays the same. Actions
completed earlier in the session remain in effect.

### Saved Data

The application uses `food-pantry.sqlite3` in the directory where it was started.
Minimum-stock thresholds, donation records, inventory, and distribution history are saved in SQLite and restored at startup. Household distribution history remains available after the application is closed and restarted, even if a distributed food item is subsequently removed from inventory.
Choose **7. Exit** to save your work. Start the program from the same directory
to load the saved data. Older databases keep their inventory and distribution
records. Existing items receive unit `units`, category `Uncategorized`, and
storage location `Unspecified`. To run a fresh demo,
launch the executable from a separate empty directory.

On the first run, the application starts with this example inventory:

| Food Item ID | Name | Quantity | Category | Storage Location | Expiration Date |
|---|---|---:|---|---|---|
| 1 | Rice | 50 bags | Grains | Dry storage | 2027-12-31 |
| 2 | Pasta | 30 boxes | Grains | Dry storage | 2027-12-31 |
| 3 | Beans | 20 cans | Canned goods | Dry storage | 2027-12-31 |

## Example Usage

Complete these steps with a fresh database:

| Step | Menu option | Input | Expected result |
|---|---:|---|---|
| Add an item | 2 | ID `4`, name `Canned Soup`, unit `cans`, category `Canned goods`, storage location `Shelf A`, quantity `20`, expiration `2028-12-31` | Canned Soup has 20 cans. |
| Record a donation | 4 | Item ID `4`, quantity `5` | Stock increases to 25 cans. |
| View inventory | 1 | No additional input | Canned Soup shows 25 cans. |
| Cancel a distribution | 5 | Household ID `1`, staff ID `1`, today's date, item ID `4`, quantity `10`, then `:cancel` at the next item ID prompt | The main menu returns and Canned Soup still has 25 cans. |
| Register a distribution | 5 | Household ID `1`, staff ID `1`, today's date, item ID `4`, quantity `3`, then item ID `0` | The distribution is recorded and 22 cans remain. |
| Remove an item | 3 | Item ID `2`, then `y` to confirm | Pasta is removed from the inventory. |
| Save and restart | 7, then 1 after restarting | Start the application from the same directory and view inventory | Canned Soup still has 22 cans and Pasta is absent. |

Enter dates in `YYYY-MM-DD` format. If the example expiration date has passed,
use a later date when adding Canned Soup.

### Invalid Input and Retries

- Entering `abc` or `2.5` at a numeric prompt repeats the prompt.
- Entering an existing ID when adding food asks for a different ID.
- Entering a blank food name asks for a name again.
- Entering an invalid date such as `2028-02-30` or an expiration date in the
  past asks for another date.
- Entering an unknown item ID when donating, distributing, or removing food
  asks for another ID.
- Requesting more units than are available asks for another quantity.

Previously entered valid fields are kept while the user corrects the invalid
answer. Rejected requests leave inventory and distribution records unchanged.

For example, with the initial stock of 50 units of Rice, choose option `5`
and request 100 units. The application asks for another quantity. Enter `5`,
then enter `0` at the next food item ID prompt to submit. Rice now has 45 units.

If no unexpired food is in stock when you choose option `5`, the application
displays a message and returns to the main menu. Expiration checks use the
current system date.

### Successful Distribution

With the initial example inventory, choose option `5` and enter:

```text
Household ID: 1
Staff ID: 1
Distribution date (YYYY-MM-DD): 2026-10-29
Food item ID (0 to submit): 1
Quantity: 5
Food item ID (0 to submit): 2
Quantity: 3
Food item ID (0 to submit): 0
```

Expected output on a fresh database while the example food is unexpired:

```text
Distribution recorded successfully.

Current inventory:
1 - Rice
Quantity: 45 bags
Category: Grains
Storage location: Dry storage
Expires: 2027-12-31
2 - Pasta
Quantity: 27 boxes
Category: Grains
Storage location: Dry storage
Expires: 2027-12-31
3 - Beans
Quantity: 20 cans
Category: Canned goods
Storage location: Dry storage
Expires: 2027-12-31
Recorded distributions: 1
```

## Run Tests

After successfully building the project, run:

```bash
ctest --test-dir build --output-on-failure --no-tests=error
```

Automated tests cover:

- Valid, zero, and negative distribution quantities.
- Accumulating quantities for repeated food item IDs.
- Successful distributions updating stock and records.
- Rejected distributions leaving inventory and records unchanged.
- Food item validation and duplicate IDs.
- Donations, including unknown items, invalid quantities, and integer overflow.
- Retrieving inventory items with their current stock.
- Calendar-date formats, month lengths, and leap-year rules.
- Numeric input validation, retry messages, and end-of-input handling.
- Adding seven calendar days across month, year, and leap-year boundaries.
- Including items expiring today and exactly seven days from today.
- Excluding expired items, zero-stock items, and items outside that window.
- Sorting expiration results and keeping different item IDs separate.
- Returning an empty result when no items qualify.
- Filtering distribution history by household ID.
- Sorting household distribution history by date, newest first.
- Returning empty history for households without distributions.
- Preserving household distribution history after closing and reopening the SQLite database.
- Keeping the original item name and unit in the history after its ID is reused.
- Upgrading distribution records from schema version 3.

Automated menu integration tests cover cancellation, item removal,
persistence after a restart, the expiration view, and messages for empty
or zero-stock inventory. The **Example Usage** steps can also be used
for manual verification.

## Continuous Integration

GitHub Actions builds the project and runs automated tests on pushes and pull
requests. Check the pull request's **Checks** tab for the current CI result.

## Current Limitations

- Changes are saved when the application exits normally. A forced shutdown can
  discard changes made during the active session.
- One application session at a time can edit a given database.
- The initial inventory is hardcoded for demonstration purposes. The sample
  items expire after `2027-12-31`.
- Household and staff IDs must be positive. The application stores them as
  entered without looking up household or staff records.
- Expiration dates are required. Support for optional expiration dates is unfinished.
- Donation records are stored in SQLite, but the console does not yet provide a donation history view or separate batch tracking.
- Distribution history can be viewed by household ID, but household and staff records are not maintained separately.
- Distribution dates can be any valid calendar date.
- Search, reports, and additional item-status features listed in the project
  goals are outside the current console workflow.
