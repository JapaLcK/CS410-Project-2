string(RANDOM LENGTH 12 test_id)
set(test_dir "${CMAKE_CURRENT_BINARY_DIR}/pantry-menu-test-${test_id}")
file(MAKE_DIRECTORY "${test_dir}")

function(run_menu input)
    file(WRITE "${test_dir}/input.txt" "${input}")

    execute_process(
        COMMAND "${APP}"
        WORKING_DIRECTORY "${test_dir}"
        INPUT_FILE "${test_dir}/input.txt"
        OUTPUT_VARIABLE output
        ERROR_VARIABLE errors
        RESULT_VARIABLE status
        TIMEOUT 10
    )

    if(NOT status STREQUAL "0")
        message(FATAL_ERROR "Pantry exited with ${status}: ${errors}\n${output}")
    endif()

    foreach(expected IN LISTS ARGN)
        string(FIND "${output}" "${expected}" match)
        if(match EQUAL -1)
            message(FATAL_ERROR "Missing expected output: ${expected}\n${output}")
        endif()
    endforeach()

    set(menu_output "${output}" PARENT_SCOPE)
endfunction()

if(LOW_STOCK)
    # Raising Rice's threshold above 50 must show it. A negative input is retried.
    run_menu("9\n8\n1\n-1\n51\n9\n"
        "No items are below their minimum stock."
        "Please enter a whole number of at least 0."
        "1 - Rice\nQuantity: 50 bags\nMinimum stock: 51 bags"
    )

    # A new process restores the threshold, then an equal threshold hides Rice.
    run_menu("9\n8\n1\n50\n9\n"
        "1 - Rice\nQuantity: 50 bags\nMinimum stock: 51 bags"
        "No items are below their minimum stock."
    )
    run_menu("9\n" "No items are below their minimum stock.")
    file(REMOVE_RECURSE "${test_dir}")
    return()
endif()

# Add 20 units, donate 5, cancel a draft for 10, then distribute 3.
run_menu(
    "2\n4\nCanned Soup\ncans\nCanned goods\nShelf A\n20\n2099-12-31\n4\n4\n5\n5\n1\n1\n2026-11-24\n4\n10\n:cancel\n1\n5\n1\n1\n2026-11-24\n4\n3\n0\n3\n2\ny\n7\n"
    "Canceled. Returning to the main menu."
    "4 - Canned Soup\nQuantity: 22 cans\nCategory: Canned goods\nStorage location: Shelf A"
    "Recorded distributions: 1"
    "Food item removed successfully."
)

# Restart, verify saved stock and distribution history, then remove all items.
run_menu(
    "1\n5\n1\n1\n2026-11-24\n4\n1\n0\n3\n1\ny\n3\n3\ny\n3\n4\ny\n7\n"
    "4 - Canned Soup\nQuantity: 22 cans\nCategory: Canned goods\nStorage location: Shelf A"
    "4 - Canned Soup\nQuantity: 21 cans\nCategory: Canned goods\nStorage location: Shelf A"
    "Recorded distributions: 2"
)

if(menu_output MATCHES "2 - Pasta")
    message(FATAL_ERROR "Removed item reappeared after restart:\n${menu_output}")
endif()

# An empty inventory stays empty after restarting.
# The expiration view should also show its empty message.
run_menu(
    "1\n6\n7\n"
    "Choose an option: Inventory is empty."
    "No items are nearing expiration."
)

# Use today's local date so this test keeps working on future days.
string(TIMESTAMP test_today "%Y-%m-%d")

# Add an item expiring today, then open the expiration view.
run_menu(
    "2\n10\nSoup\ncans\nCanned goods\nShelf A\n2\n${test_today}\n6\n7\n"
    "Items expiring today through seven days from today:"
    "10 - Soup\nQuantity: 2 cans\nExpires: ${test_today}"
)

# Distribute all remaining stock, then check both views.
run_menu(
    "5\n1\n1\n${test_today}\n10\n2\n0\n1\n6\n7\n"
    "No food is currently available for distribution."
    "10 - Soup\nQuantity: 0 cans"
    "No items are nearing expiration."
)

file(REMOVE_RECURSE "${test_dir}")
