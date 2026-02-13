#pragma once

#include <functional>
#include <unordered_map>

#include "cell.h"
#include "common.h"

class Sheet : public SheetInterface {
public:
    ~Sheet();

    void SetCell(Position pos, std::string text) override;

    const CellInterface* GetCell(Position pos) const override;
    CellInterface* GetCell(Position pos) override;

    const Cell* GetCellPtr(Position pos) const;
    Cell* GetCellPtr(Position pos);

    void ClearCell(Position pos) override;

    Size GetPrintableSize() const override;

    void PrintValues(std::ostream& output) const override;
    void PrintTexts(std::ostream& output) const override;

private:
    struct PositionHasher {
        size_t operator()(const Position& pos) const {
            return pos.row * Position::MAX_COLS + pos.col;
        }
    };

    std::unordered_map<Position, std::unique_ptr<Cell>, PositionHasher> position_to_cell_;

    void IsValidPosition(const Position& pos) const;

    std::pair<Position, Position> FindMinPrintArea() const;

    void PrintSheet(std::ostream& output, const std::function<void(const CellInterface*, std::ostream&)>& print_func) const;
};