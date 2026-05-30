/**
 * RULES:
 * > Clean Code - make things readable and add concise documentation.
 * > Error Handling - proper error handling is a must. Always check error
 * values.
 *
 * STRUCTURE (top to bottom):
 *   1. Includes, Color namespace, globals, types, enums
 *   2. Forward declarations + Doxygen  — the full "table of contents"
 *   3. main()                          — short, just wires things together
 *   4. Definitions in the same order as their declarations
 */

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// ===== Terminal Colors =====

namespace Color
{
    const char *RESET = "\033[0m";
    const char *RED = "\033[31m";
    const char *GREEN = "\033[32m";
    const char *YELLOW = "\033[33m";
    const char *CYAN = "\033[36m";
    const char *BOLD = "\033[1m";
} // namespace Color

// ===== Global Constants =====

const std::filesystem::path INVENTORY_FILE = "inventory.csv";
const std::filesystem::path AUDIT_FILE = "audit.log";

// ===== Data Types =====

struct Item
{
    std::string name;
    std::string description;
};

struct InventoryEntry
{
    std::size_t id;
    Item item;
    std::uint32_t current_stock;
    bool is_archived;
};

enum class InventoryError
{
    ItemNotFound,
    FailedToSave,
    FailedToRead,
};

// ===== Input Helpers =====

/**
 * @brief Prompt the user and read a signed integer.
 * Retries on bad input; throws on EOF or stream failure.
 *
 * @param prompt  Text shown before the input cursor.
 * @return        The integer the user typed.
 */
int get_int(const std::string &prompt);

/**
 * @brief Prompt the user and read an unsigned 32-bit integer.
 * Retries on bad input; throws on EOF or stream failure.
 *
 * @param prompt  Text shown before the input cursor.
 * @return        The unsigned integer the user typed.
 */
std::uint32_t get_uint(const std::string &prompt);

/**
 * @brief Prompt the user and read a non-empty line of text.
 * Retries on empty input; throws on EOF or stream failure.
 *
 * @param prompt  Text shown before the input cursor.
 * @return        The non-empty string the user typed.
 */
std::string get_string(const std::string &prompt);

/**
 * @brief Same as get_string but allows skipping by pressing Enter.
 * Returns the current value unchanged when the user enters nothing.
 *
 * @param prompt         Text shown before the input cursor.
 * @param current_value  The existing value to fall back to on skip.
 * @return               The new string typed, or current_value if skipped.
 */
std::string get_string_or_skip(const std::string &prompt,
                               const std::string &current_value);

/**
 * @brief Same as get_uint but allows skipping by pressing Enter.
 * Returns the current value unchanged when the user enters nothing.
 *
 * @param prompt         Text shown before the input cursor.
 * @param current_value  The existing value to fall back to on skip.
 * @return               The new std::uint32_t typed, or current_value if
 * skipped.
 */
std::uint32_t get_uint_or_skip(const std::string &prompt,
                               std::uint32_t current_value);

/**
 * @brief Trim leading and trailing whitespace from a string in place.
 * @param s  The string to trim.
 */
void trim(std::string &s);

// ===== Table Display =====

/**
 * @brief Print one horizontal rule of a table using box-drawing characters.
 *
 * @param left   Left-end junction  (e.g. "┌", "├", "└").
 * @param mid    Mid-column junction (e.g. "┬", "┼", "┴").
 * @param right  Right-end junction  (e.g. "┐", "┤", "┘").
 * @param c1..c4 Width of each column in characters.
 */
void print_table_rule(const char *left, const char *mid, const char *right,
                      int c1, int c2, int c3, int c4);

/**
 * @brief Print one data row of a table.
 * Each cell is padded to its column width; text longer than the column is
 * truncated and ended with "…".
 *
 * @param c1..c4  Cell text.
 * @param w1..w4  Column widths (must match the widths used in
 * print_table_rule).
 */
void print_table_row(const std::string &c1, const std::string &c2,
                     const std::string &c3, const std::string &c4, int w1,
                     int w2, int w3, int w4);

// ===== Menu =====

/**
 * @brief Show the main menu in a loop until the user chooses Exit.
 * Dispatches each choice to the matching submenu function.
 *
 * @param inventory  The live inventory list passed into every action.
 */
void show_menu(std::vector<InventoryEntry> &inventory);

// ===== Menu Actions =====
// These handle user interaction: they prompt, call a command, show the result.

/**
 * @brief Check if a name is already used by a non-archived entry.
 * skip_id lets modify_item exclude the entry being edited so it
 * doesn't block keeping the same name.
 *
 * @param inventory  The list to search.
 * @param name       The name to check for duplicates.
 * @param skip_id    ID of the entry to ignore during the check (default 0 =
 * none).
 * @return           True if the name is already taken, false if it's free.
 */
bool is_name_duplicate(const std::vector<InventoryEntry> &inventory,
                       const std::string &name, std::size_t skip_id = 0);

/**
 * @brief Keep prompting until the user enters a name that isn't already taken.
 * Pass skip_id when modifying so the item's current name isn't flagged.
 *
 * @param inventory  The list to check duplicates against.
 * @param prompt     Text shown before the input cursor.
 * @param skip_id    ID of the entry to ignore during duplicate check (default 0
 * = none).
 * @return           A unique, non-empty, trimmed name.
 */
std::string get_valid_name(const std::vector<InventoryEntry> &inventory,
                           const std::string &prompt, std::size_t skip_id = 0);

/**
 * @brief Prompt for item details and add it to the inventory.
 * @param inventory  The list to append the new entry to.
 */
void register_item(std::vector<InventoryEntry> &inventory);

/**
 * @brief Prompt for an ID and new details, then update that entry.
 * @param inventory  The list to search and update.
 */
void modify_item(std::vector<InventoryEntry> &inventory);

/**
 * @brief Prompt for an ID and soft-delete (archive) that entry.
 * @param inventory  The list to search and archive from.
 */
void remove_item(std::vector<InventoryEntry> &inventory);

/**
 * @brief Print all non-archived entries as a formatted table.
 * @param inventory  The list to display.
 */
void view_inventory(const std::vector<InventoryEntry> &inventory);

/**
 * @brief Write the full inventory list to the CSV file on disk.
 * @param inventory  The list to persist.
 */
void save_inventory(const std::vector<InventoryEntry> &inventory);

/**
 * @brief Read and print every line from the audit log file.
 */
void view_audit_logs();

// ===== Inventory Commands =====
// Return bool and write errors to an out-param so the caller decides
// what to display.

/**
 * @brief Append a new entry to the inventory.
 * Always succeeds; the new entry gets the next available ID.
 *
 * @param inventory  The list to append to.
 * @param item       Name and description of the new item.
 * @param stock      Starting stock count.
 */
void add_item(std::vector<InventoryEntry> &inventory, const Item &item,
              std::uint32_t stock);

/**
 * @brief Find an entry by ID and replace its item info.
 *
 * @param inventory  The list to search.
 * @param id         ID of the entry to update.
 * @param new_item   Replacement name and description.
 * @param error      Set to ItemNotFound when the ID does not exist.
 * @return           True on success, false if not found.
 */
bool update_item(std::vector<InventoryEntry> &inventory, std::size_t id,
                 const Item &new_item, std::uint32_t new_stock,
                 InventoryError &error);

/**
 * @brief Soft-delete an entry by ID (marks it as archived).
 *
 * @param inventory  The list to search.
 * @param id         ID of the entry to archive.
 * @param error      Set to ItemNotFound when the ID does not exist.
 * @return           True on success, false if not found.
 */
bool archive_item(std::vector<InventoryEntry> &inventory, std::size_t id,
                  InventoryError &error);

/**
 * @brief Write the inventory to the CSV file, overwriting previous data.
 *
 * @param inventory  The list to save.
 * @param error      Set to FailedToSave if the file cannot be opened.
 * @return           True on success, false on file error.
 */
bool save_inv(const std::vector<InventoryEntry> &inventory,
              InventoryError &error);

/**
 * @brief Load inventory entries from the CSV file.
 * Safe to call on first run when the file does not exist yet.
 *
 * @param inventory  The vector to populate.
 * @param error      Set to FailedToRead if the file cannot be opened.
 * @return           True on success or when the file simply doesn't exist;
 *                   false on a hard read error.
 */
bool read_inv(std::vector<InventoryEntry> &inventory, InventoryError &error);

// ===== Logging =====
// Every log_* function formats a message and passes it to log_to_file.
// log_to_file is the single point that actually touches the audit file.

/**
 * @brief Append a single timestamped line to the audit log.
 *
 * @param message  The message to write (no timestamp needed; it's added here).
 * @return         True if written successfully, false on file error.
 */
bool log_to_file(const std::string &message);

/**
 * @brief Log a successful item registration.
 * @param entry  The entry that was just added.
 * @return       True if written, false on file error.
 */
bool log_registration(const InventoryEntry &entry);

/**
 * @brief Log a successful item modification, recording what changed.
 * @param prev  Entry state before the update.
 * @param next  Entry state after the update.
 * @return      True if written, false on file error.
 */
bool log_modification(const InventoryEntry &prev, const InventoryEntry &next);

/**
 * @brief Log a successful item archival.
 * @param entry  The entry that was just archived.
 * @return       True if written, false on file error.
 */
bool log_archived(const InventoryEntry &entry);

/**
 * @brief Log a successful inventory save.
 * @param inventory  The inventory that was saved (used for the entry count).
 * @return           True if written, false on file error.
 */
bool log_inv_save(const std::vector<InventoryEntry> &inventory);

// ===== Entry Point =====

int main()
{
    std::vector<InventoryEntry> inventory;

    // Load whatever was saved in a previous session before showing the menu.
    InventoryError err = InventoryError::FailedToRead;
    if (!read_inv(inventory, err))
    {
        std::cout
            << Color::YELLOW
            << "  Warning: could not read inventory file. Starting fresh.\n"
            << Color::RESET;
    }

    show_menu(inventory);
    return 0;
}

// ===== Input Helper Definitions =====

// Trims leading and trailing whitespace from a string in place.
void trim(std::string &s)
{
    // Trim leading whitespace
    std::size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos)
    {
        s.clear();
        return;
    }
    s.erase(0, start);

    // Trim trailing whitespace
    std::size_t end = s.find_last_not_of(" \t\r\n");
    s.erase(end + 1);
}

int get_int(const std::string &prompt)
{
    int input;

    while (true)
    {
        std::cout << prompt;

        if (!(std::cin >> input))
        {
            if (std::cin.eof())
                throw std::runtime_error("User exit confirmed.");
            if (std::cin.bad())
                throw std::runtime_error("Input failure. Can't read.");

            // Bad input (e.g. "abc") clear the stream and retry.
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << Color::RED
                      << "  Invalid input. Please enter a number.\n"
                      << Color::RESET;
            continue;
        }

        // Flush the leftover newline so the next read starts clean.
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return input;
    }
}

std::uint32_t get_uint(const std::string &prompt)
{
    std::uint32_t input;

    while (true)
    {
        std::cout << prompt;

        if (!(std::cin >> input))
        {
            if (std::cin.eof())
            {
                throw std::runtime_error("User exit confirmed.");
            }
            if (std::cin.bad())
            {
                throw std::runtime_error("Input failure. Can't read.");
            }

            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << Color::RED
                      << "  Invalid input. Please enter a positive number.\n"
                      << Color::RESET;
            continue;
        }

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return input;
    }
}

std::string get_string(const std::string &prompt)
{
    std::string input;

    while (true)
    {
        std::cout << prompt;

        if (!std::getline(std::cin, input))
        {
            if (std::cin.eof())
                throw std::runtime_error("User exit confirmed.");
            if (std::cin.bad())
                throw std::runtime_error("Input failure. Can't read.");

            // Bad input, clear and retry.
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        // Trim first
        trim(input);

        if (input.empty())
        {
            std::cout << Color::RED
                      << "  Input must not be empty. Please try again.\n"
                      << Color::RESET;
            continue;
        }

        return input;
    }
}

// Same as get_string above but optional
std::string get_string_or_skip(const std::string &prompt,
                               const std::string &current_value)
{
    std::cout << prompt << "(current: " << current_value << ", Enter to skip) ";

    std::string input;

    if (!std::getline(std::cin, input))
    {
        if (std::cin.eof())
            throw std::runtime_error("User exit confirmed.");
        if (std::cin.bad())
            throw std::runtime_error("Input failure. Can't read.");

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return current_value; // Stream failure so we keep the original.
    }

    trim(input);

    // Empty means the user pressed Enter to skip so return the original
    // untouched.
    return input.empty() ? current_value : input;
}

// Same as get_uint above but optional
std::uint32_t get_uint_or_skip(const std::string &prompt,
                               std::uint32_t current_value)
{
    std::cout << prompt << "(current: " << current_value << ", Enter to skip) ";

    std::string input;

    if (!std::getline(std::cin, input))
    {
        if (std::cin.eof())
            throw std::runtime_error("User exit confirmed.");
        if (std::cin.bad())
            throw std::runtime_error("Input failure. Can't read.");

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return current_value; // Stream failure so we keep the original.
    }

    trim(input);

    // Empty means the user pressed Enter to skip so return the original
    // untouched.
    if (input.empty())
        return current_value;

    // Try to parse what they typed as an unsigned integer.
    try
    {
        return static_cast<std::uint32_t>(std::stoul(input));
    }
    catch (...)
    {
        // Bad input (e.g. "abc") — keep the original and warn.
        std::cout << Color::RED << "  Invalid input. Keeping current value.\n"
                  << Color::RESET;
        return current_value;
    }
}

// ===== Table Display Definitions =====

void print_table_rule(const char *left, const char *mid, const char *right,
                      int c1, int c2, int c3, int c4)
{
    // This just print lines
    std::cout << left;
    for (int i = 0; i < c1; i++)
        std::cout << "─";
    std::cout << mid;
    for (int i = 0; i < c2; i++)
        std::cout << "─";
    std::cout << mid;
    for (int i = 0; i < c3; i++)
        std::cout << "─";
    std::cout << mid;
    for (int i = 0; i < c4; i++)
        std::cout << "─";
    std::cout << right << "\n";
}

void print_table_row(const std::string &c1, const std::string &c2,
                     const std::string &c3, const std::string &c4, int w1,
                     int w2, int w3, int w4)
{
    // Pad a string to fit a column width and truncate with "…" when too long.
    auto fit = [](const std::string &s, int w) -> std::string
    {
        // Truncate the content
        if ((int)s.size() > w - 2)
        {
            return " " + s.substr(0, w - 4) + "…  ";
        }

        // Keep as is
        return " " + s + std::string(w - 1 - (int)s.size(), ' ');
    };

    std::cout << "│" << fit(c1, w1) << "│" << fit(c2, w2) << "│" << fit(c3, w3)
              << "│" << fit(c4, w4) << "│\n";
}

// ===== Menu Definition =====

void show_menu(std::vector<InventoryEntry> &inventory)
{
    // Loop here instead of recursing — recursing would grow the stack
    // every time the user picks an action.
    while (true)
    {
        std::cout << '\n'
                  << Color::BOLD << Color::CYAN << "┎───────────────────────┒\n"
                  << "┃  Inventory System <3  ┃\n"
                  << "┖───────────────────────┚\n"
                  << Color::RESET << '\n'
                  << Color::CYAN << "What do you want to do?\n"
                  << Color::RESET << '\n'
                  << Color::CYAN << "  [1]: Register an item to inventory.\n"
                  << "  [2]: Update item information in inventory.\n"
                  << "  [3]: Remove an item from the inventory.\n"
                  << "  [4]: View inventory content.\n"
                  << "  [5]: Save inventory to file.\n"
                  << "  [6]: View audit logs.\n"
                  << "  [0]: Exit.\n"
                  << Color::RESET << '\n';

        std::uint32_t choice = get_uint("  $>: ");

        switch (choice)
        {
        case 1:
            register_item(inventory);
            break;
        case 2:
            modify_item(inventory);
            break;
        case 3:
            remove_item(inventory);
            break;
        case 4:
            view_inventory(inventory);
            break;
        case 5:
            save_inventory(inventory);
            break;
        case 6:
            view_audit_logs();
            break;
        default:
            std::cout << '\n'
                      << Color::GREEN
                      << "  Exiting. Thank you for using the application!\n"
                      << Color::RESET << '\n';
            save_inventory(inventory);
            return; // The only exit from the loop.
        }
    }
}

// ===== Menu Action Definitions =====

// Check if a name is already used by a non-archived entry.
// skip_id lets modify_item exclude the entry being edited so it
// doesn't block keeping the same name.
bool is_name_duplicate(const std::vector<InventoryEntry> &inventory,
                       const std::string &name, std::size_t skip_id)
{
    for (const auto &e : inventory)
    {
        if (e.is_archived)
            continue; // Archived names are free to reuse.
        if (e.id == skip_id)
            continue; // Skip the entry currently being modified.
        if (e.item.name == name)
            return true;
    }

    return false;
}

// Keep prompting until the user enters a name that isn't already taken.
// Pass skip_id when modifying so the item's current name isn't flagged.
std::string get_valid_name(const std::vector<InventoryEntry> &inventory,
                           const std::string &prompt, std::size_t skip_id)
{
    std::string name;

    while (true)
    {
        name = get_string(prompt);

        // Make sure that the name must contain a character
        // So we check if a "character" that is not a number exists.
        auto it = name.find_first_not_of("1234567890");
        if (it == std::string::npos) {
            // No character has been found
            std::cout << Color::RED
                      << "Invalid name. Must at least contain a letter character.\n"
                      << Color::RESET;
            continue;
        }

        if (is_name_duplicate(inventory, name, skip_id))
        {
            // We got a copy, prevent copies
            // Make them retry
            continue;

            // Then warn the user about it
            std::cout << Color::RED
                      << "  A product with same name already exists.\n"
                      << Color::RESET;
        }
        else
        {
            break;
        }
    }

    return name;
}

void register_item(std::vector<InventoryEntry> &inventory)
{
    std::cout << "\n"
              << Color::BOLD << Color::CYAN << "  [ Register New Item ]\n"
              << Color::RESET;

    // Create new item
    Item item;

    // Set item informations
    item.name = get_valid_name(inventory, "  Name        : ");
    item.description = get_string("  Description : ");
    std::uint32_t stock = get_uint("  Stock       : ");

    // Add to inventory
    add_item(inventory, item, stock);

    std::cout << Color::GREEN
              << "  Item registered! ID: " << inventory.back().id << "\n"
              << Color::RESET;

    // Log it
    log_registration(inventory.back());
}

void modify_item(std::vector<InventoryEntry> &inventory)
{
    std::cout << "\n"
              << Color::BOLD << Color::CYAN << "  [ Modify Item ]\n"
              << Color::RESET;

    // Get id to modify
    std::size_t id = get_uint("  Item ID to modify : ");

    // Get the old info now so we can log the before/after diff.
    InventoryEntry old_entry;
    bool found = false;
    for (const auto &e : inventory)
    {
        if (e.id == id)
        {
            old_entry = e;
            found = true;
            break;
        }
    }

    if (!found)
    {
        std::cout << Color::RED << "  Item not found.\n"
                  << Color::RESET;
        return;
    }

    Item new_info;

    // Name is skippable but still duplicate-checked if the user types
    // something. Pass the current ID so the item's own name isn't flagged as a
    // duplicate.
    while (true)
    {
        new_info.name =
            get_string_or_skip("  New Name          : ", old_entry.item.name);

        // If they skipped (kept the same name) or typed a unique name, we're
        // good.
        if (new_info.name == old_entry.item.name)
            break;
        if (!is_name_duplicate(inventory, new_info.name, id))
            break;

        // They typed a name that belongs to a different item reject it.
        std::cout << Color::RED
                  << "  A product with same name already exists.\n"
                  << Color::RESET;
    }

    new_info.description = get_string_or_skip("  New description   : ",
                                              old_entry.item.description);
    std::uint32_t new_stock =
        get_uint_or_skip("  New Stock         : ", old_entry.current_stock);

    InventoryError err = InventoryError::ItemNotFound;
    if (!update_item(inventory, id, new_info, new_stock, err))
    {
        std::cout << Color::RED << "  Failed to update item.\n"
                  << Color::RESET;
        return;
    }

    // Find the updated entry to pass both sides to the logger.
    for (const auto &e : inventory)
    {
        if (e.id == id)
        {
            log_modification(old_entry, e);
            break;
        }
    }

    std::cout << Color::GREEN << "  Item updated.\n"
              << Color::RESET;
}

void remove_item(std::vector<InventoryEntry> &inventory)
{
    std::cout << "\n"
              << Color::BOLD << Color::CYAN << "  [ Archive Item ]\n"
              << Color::RESET;

    std::size_t id = get_uint("  Item ID to archive : ");

    // Get old info before archiving so the logger has the name.
    InventoryEntry old_entry;
    bool found = false;
    for (const auto &e : inventory)
    {
        if (e.id == id)
        {
            old_entry = e;
            found = true;
            break;
        }
    }

    if (!found)
    {
        std::cout << Color::RED << "  Item not found.\n"
                  << Color::RESET;
        return;
    }

    InventoryError err = InventoryError::ItemNotFound;
    archive_item(inventory, id, err);
    log_archived(old_entry);

    std::cout << Color::GREEN << "  Item archived.\n"
              << Color::RESET;
}

void view_inventory(const std::vector<InventoryEntry> &inventory)
{
    // How wide should the column be for each columns
    // These are magic numbers btw feel free to change it
    const int W_ID = 6;
    const int W_NAME = 22;
    const int W_DESC = 30;
    const int W_STCK = 10;

    std::cout << "\n"
              << Color::BOLD << Color::CYAN;
    print_table_rule("┌", "┬", "┐", W_ID, W_NAME, W_DESC, W_STCK);
    print_table_row("ID", "Name", "Description", "Stock", W_ID, W_NAME, W_DESC,
                    W_STCK);
    print_table_rule("├", "┼", "┤", W_ID, W_NAME, W_DESC, W_STCK);
    std::cout << Color::RESET;

    // Print if no item to show
    bool any_visible = false;
    for (const auto &e : inventory)
    {
        // Skip 'deleted' items
        if (e.is_archived)
            continue;

        // Print the row
        print_table_row(std::to_string(e.id), e.item.name, e.item.description,
                        std::to_string(e.current_stock), W_ID, W_NAME, W_DESC,
                        W_STCK);
        any_visible = true;
    }

    if (!any_visible)
    {
        // Center a message across the full table width.
        std::string msg = "No items in inventory.";
        int total = W_ID + W_NAME + W_DESC + W_STCK + 3;
        int pad = (total - (int)msg.size()) / 2;

        std::string left_padding = std::string(pad, ' ');
        std::string right_padding =
            std::string(total - pad - (int)msg.size(), ' ');

        std::cout << "│" << left_padding << msg << right_padding << "│\n";
    }

    // Print the bottom design of the table-view of inventory
    std::cout << Color::CYAN;
    print_table_rule("└", "┴", "┘", W_ID, W_NAME, W_DESC, W_STCK);
    std::cout << Color::RESET << "\n";
}

void save_inventory(const std::vector<InventoryEntry> &inventory)
{
    // We call a function in-charge of manipulating the inventory
    // Then we check for error and show it to the user.
    InventoryError err = InventoryError::FailedToSave;
    if (!save_inv(inventory, err))
    {
        std::cout << Color::RED << "  Failed to save inventory.\n"
                  << Color::RESET;
        return;
    }

    std::cout << Color::GREEN << "  Inventory saved to " << INVENTORY_FILE
              << "\n"
              << Color::RESET;
    log_inv_save(inventory);
}

void view_audit_logs()
{
    // Check if file exist
    if (!std::filesystem::exists(AUDIT_FILE))
    {
        std::cout << Color::YELLOW << "  No audit log found.\n"
                  << Color::RESET;
        return;
    }

    // Open the file
    std::ifstream file(AUDIT_FILE);
    if (!file.is_open())
    {
        std::cout << Color::RED << "  Could not open audit log.\n"
                  << Color::RESET;
        return;
    }

    std::cout << "\n"
              << Color::BOLD << Color::CYAN << "  [ Audit Log ]\n"
              << Color::RESET;

    // Print line-by-line
    std::string line;
    while (std::getline(file, line))
    {
        std::cout << "  " << line << "\n";
    }

    std::cout << "\n";
}

// ===== Inventory Command Definitions =====

void add_item(std::vector<InventoryEntry> &inventory, const Item &item,
              std::uint32_t stock)
{
    InventoryEntry entry;
    entry.id = inventory.size() + 1;
    entry.item = item;
    entry.current_stock = stock;
    entry.is_archived = false;

    // Now we add it to inventory
    inventory.push_back(entry);
}

bool update_item(std::vector<InventoryEntry> &inventory, std::size_t id,
                 const Item &new_item, std::uint32_t new_stock,
                 InventoryError &error)
{
    // We check and replace the item information
    for (auto &e : inventory)
    {
        if (e.id == id)
        {
            e.item = new_item;
            e.current_stock = new_stock;
            return true;
        }
    }

    error = InventoryError::ItemNotFound;
    return false;
}

bool archive_item(std::vector<InventoryEntry> &inventory, std::size_t id,
                  InventoryError &error)
{
    // We check and archive
    for (auto &e : inventory)
    {
        if (e.id == id)
        {
            e.is_archived = true;
            return true;
        }
    }

    error = InventoryError::ItemNotFound;
    return false;
}

bool save_inv(const std::vector<InventoryEntry> &inventory,
              InventoryError &error)
{
    // We open the file while erasing previous content through `std::ios::trunc`
    std::ofstream file(INVENTORY_FILE, std::ios::trunc);

    if (!file.is_open())
    {
        error = InventoryError::FailedToSave;
        return false;
    }

    // The header of the CSV
    file << "id,name,description,total_stock,is_archived\n";

    // Now we save each item in the inventory per row
    for (const auto &e : inventory)
    {
        file << e.id << "," << e.item.name << "," << e.item.description << ","
             << e.current_stock << "," << (e.is_archived ? "1" : "0") << "\n";
    }

    return file.good();
}

bool read_inv(std::vector<InventoryEntry> &inventory, InventoryError &error)
{
    if (!std::filesystem::exists(INVENTORY_FILE))
        return true; // First run OK.

    std::ifstream file(INVENTORY_FILE);
    if (!file.is_open())
    {
        error = InventoryError::FailedToRead;
        return false;
    }

    std::string line;
    std::getline(file, line); // Skip the CSV header row.

    while (std::getline(file, line))
    {
        std::stringstream ss(line);
        std::string col;
        InventoryEntry e;

        // Column order: id, name, description, total_stock, is_archived
        std::getline(ss, col, ',');
        e.id = std::stoul(col);

        std::getline(ss, col, ',');
        e.item.name = col;

        std::getline(ss, col, ',');
        e.item.description = col;

        std::getline(ss, col, ',');
        e.current_stock = std::stoul(col);

        std::getline(ss, col, ',');
        e.is_archived = (col == "1");

        inventory.push_back(e);
    }

    return true;
}

// ===== Logging Definitions =====

static std::string current_timestamp()
{
    std::time_t now = std::time(nullptr);
    char buf[20];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&now));
    return buf;
}

bool log_to_file(const std::string &message)
{
    // We open the file then read the previous content
    // then append our insertion to it
    std::ofstream file(AUDIT_FILE, std::ios::app);
    if (!file.is_open())
        return false;

    // Now we really save the content per line
    file << "[" << current_timestamp() << "] " << message << "\n";

    // We return if all is well
    return file.good();
}

bool log_registration(const InventoryEntry &entry)
{
    std::string msg = "REGISTER | id=" + std::to_string(entry.id) +
                      " | name=\"" + entry.item.name + "\"" +
                      " | stock=" + std::to_string(entry.current_stock) +
                      " | OK";
    return log_to_file(msg);
}

bool log_modification(const InventoryEntry &prev, const InventoryEntry &next)
{
    std::string msg = "MODIFY   | id=" + std::to_string(prev.id);

    // Only record fields that actually changed.
    if (prev.item.name != next.item.name)
    {
        msg +=
            " | name=\"" + prev.item.name + "\" -> \"" + next.item.name + "\"";
    }

    if (prev.item.description != next.item.description)
    {
        msg += " | desc=\"" + prev.item.description + "\" -> \"" +
               next.item.description + "\"";
    }

    if (prev.current_stock != next.current_stock)
    {
        msg += " | stock=" + std::to_string(prev.current_stock) + " -> " +
               std::to_string(next.current_stock);
    }

    msg += " | OK";
    return log_to_file(msg);
}

bool log_archived(const InventoryEntry &entry)
{
    std::string msg = "ARCHIVE  | id=" + std::to_string(entry.id) +
                      " | name=\"" + entry.item.name + "\"" + " | OK";
    return log_to_file(msg);
}

bool log_inv_save(const std::vector<InventoryEntry> &inventory)
{
    std::string msg =
        "SAVE     | entries=" + std::to_string(inventory.size()) + " | OK";
    return log_to_file(msg);
}