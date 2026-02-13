#include <algorithm>
#include <cctype>
#include <sstream>

#include "common.h"

const int LETTERS = 26;
const int MAX_POSITION_LENGTH = 17;
const int MAX_POS_LETTER_COUNT = 3;

const Position Position::NONE = {-1, -1};

bool Position::operator==(const Position rhs) const { return row == rhs.row && col == rhs.col; }

bool Position::operator<(const Position rhs) const { return std::tie(row, col) < std::tie(rhs.row, rhs.col); }

bool Position::IsValid() const { return row >= 0 && col >= 0 && row < MAX_ROWS && col < MAX_COLS; }

std::string Position::ToString() const {
    if (!IsValid()) {
        return {};
    }

    int current_col = col;
    std::string col_str;
    while (current_col >= 0) {
        char letter = 'A' + static_cast<char>(current_col % LETTERS);
        col_str.insert(col_str.begin(), letter);
        current_col = current_col / LETTERS - 1;
    }

    return col_str + std::to_string(row + 1);
}

Position Position::FromString(std::string_view str) {
    auto it = std::find_if(str.begin(), str.end(), [](const char c) { return !(std::isalpha(c) && std::isupper(c)); });

    auto letters_len = static_cast<std::string_view::size_type>(std::distance(str.begin(), it));
    auto letters = str.substr(0, letters_len);
    auto digits = str.substr(letters_len);

    if (letters.empty() || digits.empty() || letters.size() > MAX_POS_LETTER_COUNT || !std::isdigit(digits[0]) ||
        std::any_of(digits.begin(), digits.end(), [](const char c) { return !std::isdigit(c); })) {
        return Position::NONE;
    }

    int row;
    try {
        row = std::stoi(std::string(digits));
    } catch (const std::exception&) {
        return Position::NONE;
    }

    int col = 0;
    for (char c : letters) {
        col = col * LETTERS + (c - 'A' + 1);
    }

    return {row - 1, col - 1};
}

bool Size::operator==(Size rhs) const { return cols == rhs.cols && rows == rhs.rows; }