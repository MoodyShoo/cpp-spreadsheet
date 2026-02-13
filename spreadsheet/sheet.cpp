#include "sheet.h"

#include <algorithm>
#include <functional>
#include <iostream>
#include <optional>

#include "cell.h"
#include "common.h"

using namespace std::literals;

inline constexpr char TAB_SIGN = '\t';
inline constexpr char NEXT_LINE_SIGN = '\n';

Sheet::~Sheet() {}

void Sheet::SetCell(Position pos, std::string text) {
    IsValidPosition(pos);

    if (!position_to_cell_.count(pos)) {
        position_to_cell_[pos] = std::make_unique<Cell>(*this);
    }

    position_to_cell_[pos]->Set(std::move(text));
}

const CellInterface* Sheet::GetCell(Position pos) const { return GetCellPtr(pos); }

CellInterface* Sheet::GetCell(Position pos) { return GetCellPtr(pos); }

const Cell* Sheet::GetCellPtr(Position pos) const { return const_cast<Sheet*>(this)->GetCellPtr(pos); }

Cell* Sheet::GetCellPtr(Position pos) {
    IsValidPosition(pos);

    auto it = position_to_cell_.find(pos);
    return it != position_to_cell_.end() ? it->second.get() : nullptr;
}

void Sheet::ClearCell(Position pos) {
    IsValidPosition(pos);

    auto it = position_to_cell_.find(pos);
    if (it != position_to_cell_.end()) {
        it->second.get()->Clear();
        position_to_cell_.erase(it);
    }
}

Size Sheet::GetPrintableSize() const {
    if (position_to_cell_.empty()) {
        return {};
    }

    auto [min_pos, max_pos] = FindMinPrintArea();
    return {max_pos.row - min_pos.row + 1, max_pos.col - min_pos.col + 1};
}

void Sheet::PrintValues(std::ostream& output) const {
    PrintSheet(output, [](const CellInterface* cell, std::ostream& out) {
        if (cell) {
            if (std::holds_alternative<double>(cell->GetValue())) {
                out << std::get<double>(cell->GetValue());
            } else if (std::holds_alternative<std::string>(cell->GetValue())) {
                out << std::get<std::string>(cell->GetValue());
            } else {
                out << std::get<FormulaError>(cell->GetValue());
            }
        }
    });
}

void Sheet::PrintTexts(std::ostream& output) const {
    PrintSheet(output, [](const CellInterface* cell, std::ostream& out) {
        if (cell) {
            out << cell->GetText();
        }
    });
}

void Sheet::IsValidPosition(const Position& pos) const {
    if (!pos.IsValid()) {
        throw InvalidPositionException("Incorrect cell position: "s + pos.ToString());
    }
}

std::pair<Position, Position> Sheet::FindMinPrintArea() const {
    Position min_pos{0, 0};
    Position max_pos{0, 0};

    for (const auto& [position, cell] : position_to_cell_) {
        min_pos.row = std::min(min_pos.row, position.row);
        min_pos.col = std::min(min_pos.col, position.col);

        max_pos.row = std::max(max_pos.row, position.row);
        max_pos.col = std::max(max_pos.col, position.col);
    }

    return {min_pos, max_pos};
}

void Sheet::PrintSheet(std::ostream& output,
                       const std::function<void(const CellInterface*, std::ostream&)>& print_func) const {
    if (position_to_cell_.empty()) {
        return;
    }

    auto [min_pos, max_pos] = FindMinPrintArea();
    for (int row = min_pos.row; row <= max_pos.row; ++row) {
        for (int col = min_pos.col; col <= max_pos.col; ++col) {
            const auto current_cell = GetCell({row, col});
            print_func(current_cell, output);

            if (col != max_pos.col) {
                output << TAB_SIGN;
            }
        }
        output << NEXT_LINE_SIGN;
    }
}

std::unique_ptr<SheetInterface> CreateSheet() { return std::make_unique<Sheet>(); }