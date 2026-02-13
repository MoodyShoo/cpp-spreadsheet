#include "cell.h"
#include "sheet.h"
#include "common.h"

#include <cassert>
#include <iostream>
#include <optional>
#include <string>
#include <queue>

using namespace std;

class Cell::Impl {
public:
    virtual string GetText() const = 0;
    virtual Value GetValue() const = 0;
    virtual void CacheInvalidate() {};
    virtual vector<Position> GetReferencedCells() const { return {}; };
};

class Cell::EmptyImpl : public Cell::Impl {
public:
    EmptyImpl() = default;
    ~EmptyImpl() = default;

    string GetText() const override { return {}; }
    Value GetValue() const override { return {}; }
};

class Cell::TextImpl : public Cell::Impl {
public:
    TextImpl(string text) : text_(std::move(text)) {}

    ~TextImpl() = default;

    string GetText() const override { return text_; }
    Value GetValue() const override {
        if (text_.front() == ESCAPE_SIGN) {
            return text_.substr(1);
        }

        return text_;
    }

private:
    string text_;
};

class Cell::FormulaImpl : public Cell::Impl {
public:
    FormulaImpl(string&& text, const SheetInterface& sheet) : formula_(ParseFormula(text.substr(1))), sheet_(sheet) {}

    ~FormulaImpl() = default;

    string GetText() const override { return FORMULA_SIGN + formula_->GetExpression(); }

    // Если не ошибаюсь, то тут используется ленивое вычисление (вызов функции только тогда когда это нужно)
    Value GetValue() const override {
        if (!cache_.has_value()) {
            cache_ = formula_->Evaluate(sheet_);
        }

        auto result = cache_.value();

        if (holds_alternative<FormulaError>(result)) {
            return get<FormulaError>(result);
        }

        return get<double>(result);
    }

    void CacheInvalidate() override { cache_.reset(); }

    vector<Position> GetReferencedCells() const override { return formula_->GetReferencedCells(); }

private:
    unique_ptr<FormulaInterface> formula_;
    const SheetInterface& sheet_;
    mutable optional<FormulaInterface::Value> cache_;
};

Cell::Cell(Sheet& sheet) : sheet_(sheet) {}

Cell::~Cell() {}

void Cell::Set(string text) {
    if (text.empty()) {
        Clear();
    } else if (text.size() > 1 && text[0] == FORMULA_SIGN) {
        impl_ = make_unique<FormulaImpl>(std::move(text), sheet_);
    } else {
        impl_ = make_unique<TextImpl>(std::move(text));
    }
    SetReferencedCells(*impl_);
    ClearCache();
}

void Cell::Clear() { impl_ = make_unique<EmptyImpl>(); }

Cell::Value Cell::GetValue() const { return impl_->GetValue(); }

string Cell::GetText() const { return impl_->GetText(); }

void Cell::ClearCache() {
    impl_->CacheInvalidate();
    for (const auto& cell : referenced_cells_) {
        cell->ClearCache();
    }
}

using ConstCellPtr = const Cell*;

// Использует BFS
bool Cell::IsCircularDependency(const Impl& impl) const {
    unordered_set<ConstCellPtr> referenced_cells;
    for (const auto& pos : impl.GetReferencedCells()) {
        referenced_cells.insert(sheet_.GetCellPtr(pos));
    }

    unordered_set<ConstCellPtr> visited;
    queue<ConstCellPtr> q;
    
    q.push(this);

    while (!q.empty()) {
        auto cur  = q.front();
        q.pop();

        if (referenced_cells.count(cur)) {
            return true;
        }

        for (const auto cell : cur->referenced_cells_) {
            q.push(cell);
        }
    }

    return false;
}

void Cell::SetReferencedCells(Impl& impl)  {
    if (IsCircularDependency(impl)) {
        throw CircularDependencyException("Value of cell \"" + impl.GetText() + "\" causes a circular dependency");
    }

    for (const auto& pos : impl.GetReferencedCells()) {
        if (auto cell = static_cast<Cell*>(sheet_.GetCell(pos)); !cell) {
            sheet_.SetCell(pos, {});
        }
        auto cell = static_cast<Cell*>(sheet_.GetCell(pos));
        cell->referenced_cells_.insert(this);
    }
}