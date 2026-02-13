#include "formula.h"

#include <algorithm>
#include <cassert>
#include <cctype>
#include <sstream>

#include "FormulaAST.h"

using namespace std::literals;

// --- FormulaError ---

FormulaError::FormulaError(Category category) : category_(std::move(category)) {}

FormulaError::Category FormulaError::GetCategory() const { return category_; }

bool FormulaError::operator==(FormulaError rhs) const { return category_ == rhs.category_; }

std::string_view FormulaError::ToString() const {
    switch (category_) {
    case Category::Arithmetic:
        return "#ARITHM!"sv;
    case Category::Ref:
        return "#REF!"sv;
    case Category::Value:
        return "#VALUE!"sv;
    }
    return {};
}

std::ostream& operator<<(std::ostream& output, FormulaError fe) { return output << fe.ToString(); }

// --- Formula ---

namespace {
    class Formula : public FormulaInterface {
    public:
        // Реализуйте следующие методы:
        explicit Formula(std::string expression) try : ast_(ParseFormulaAST(expression)) {
        } catch (const std::exception& e) {
            std::throw_with_nested(FormulaException(e.what()));
        }

        Value Evaluate(const SheetInterface& sheet) const override {
            const Argument arg = [&sheet](const Position& pos) {
                const auto cell = sheet.GetCell(pos);

                double num = 0.0;
                if (std::holds_alternative<double>(cell->GetValue())) {
                    return std::get<double>(cell->GetValue());
                } else if (std::holds_alternative<FormulaError>(cell->GetValue())) {
                    throw std::get<FormulaError>(cell->GetValue());
                } else if (std::holds_alternative<std::string>(cell->GetValue())) {
                    std::string value = std::get<std::string>(cell->GetValue());
                    if (!value.empty()) {
                        std::istringstream in(value);
                        if (!(in >> num) || !in.eof()) {
                            throw FormulaError(FormulaError::Category::Value);
                        }
                    }
                }
                return num;
            };

            try {
                return ast_.Execute(arg);
            } catch (FormulaError& e) {
                return e;
            }
        }

        std::string GetExpression() const override {
            std::ostringstream out;
            ast_.PrintFormula(out);
            return out.str();
        }

        std::vector<Position> GetReferencedCells() const override {
            std::vector<Position> result;
            const auto& flist_cells = ast_.GetCells();
            result.reserve(distance(flist_cells.begin(), flist_cells.end()));

            for (const auto& cell : flist_cells) {
                if (cell.IsValid()) {
                    result.push_back(cell);
                }
            }

            result.resize(std::unique(result.begin(), result.end()) - result.begin());

            return result;
        }

    private:
        FormulaAST ast_;
    };
}  // namespace

std::unique_ptr<FormulaInterface> ParseFormula(std::string expression) {
    return std::make_unique<Formula>(std::move(expression));
}