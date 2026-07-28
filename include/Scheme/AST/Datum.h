#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include <Scheme/Reader/SourceLocation.h>

// Forward-declare llvm::raw_ostream before entering our namespace
namespace llvm {
class raw_ostream;
}

namespace scheme::datum {

struct Datum;
struct PairDatum;
struct VectorDatum;
using DatumPtr = std::unique_ptr<Datum>;

struct BooleanDatum { bool value; };
struct IntegerDatum { std::int64_t value; };
struct FloatDatum { double value; };
struct CharacterDatum { char32_t value; };
struct StringDatum { std::string value; };
struct SymbolDatum { std::string name; };
struct NilDatum {};

struct PairDatum { DatumPtr car; DatumPtr cdr; };
struct VectorDatum { std::vector<DatumPtr> elements; };

struct Datum {
  SourceLocation span;
  std::variant<BooleanDatum, IntegerDatum, FloatDatum, CharacterDatum,
               StringDatum, SymbolDatum, NilDatum, PairDatum, VectorDatum>
      value;

  template <typename T>
    requires std::constructible_from<decltype(value), T>
  Datum(SourceLocation loc, T &&v) : span(loc), value(std::forward<T>(v)) {}
  Datum() = default;

  template <typename Visitor> decltype(auto) visit(Visitor &&v) {
    return std::visit(std::forward<Visitor>(v), value);
  }
  template <typename Visitor> decltype(auto) visit(Visitor &&v) const {
    return std::visit(std::forward<Visitor>(v), value);
  }
  template <typename T> [[nodiscard]] auto is() const -> bool {
    return std::holds_alternative<T>(value);
  }
  template <typename T> [[nodiscard]] auto as() -> T & {
    return std::get<T>(value);
  }
  template <typename T> [[nodiscard]] auto as() const -> T const & {
    return std::get<T>(value);
  }
};

[[nodiscard]] inline auto makeDatum(auto &&...args) -> DatumPtr {
  return std::make_unique<Datum>(std::forward<decltype(args)>(args)...);
}

void printDatum(Datum const &datum, llvm::raw_ostream &os);

} // namespace scheme::datum
