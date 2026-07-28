#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include <Scheme/AST/Datum.h>
#include <Scheme/Reader/SourceLocation.h>

namespace scheme::ast {

struct LiteralExpr;
struct VariableExpr;
struct QuoteExpr;
struct LambdaExpr;
struct IfExpr;
struct BeginExpr;
struct SetExpr;
struct DefineExpr;
struct CallExpr;
struct VectorExpr;

using ASTNodePtr = std::unique_ptr<struct ASTNode>;

// ---------------------------------------------------------------------------
// Literal value types
// ---------------------------------------------------------------------------
using LiteralValue = std::variant<bool, std::string, std::int64_t, double,
                                  char32_t, std::monostate>;

[[nodiscard]] auto literalToString(LiteralValue const &val) -> std::string;

// ---------------------------------------------------------------------------
// AST node types
// ---------------------------------------------------------------------------

struct LiteralExpr {
  SourceLocation loc;
  LiteralValue value;
};

struct VariableExpr {
  SourceLocation loc;
  std::string name;
};

struct QuoteExpr {
  SourceLocation loc;
  datum::DatumPtr datum; // raw datum, not an expression
};

struct LambdaExpr {
  SourceLocation loc;
  std::vector<std::string> fixedParams;
  std::optional<std::string> restParam; // variadic or dotted rest
  std::vector<ASTNodePtr> body;
};

struct IfExpr {
  SourceLocation loc;
  ASTNodePtr test;
  ASTNodePtr consequent;
  ASTNodePtr alternate; // nullptr ⇒ omitted
};

struct BeginExpr {
  SourceLocation loc;
  std::vector<ASTNodePtr> exprs; // empty = unspecified
};

struct SetExpr {
  SourceLocation loc;
  std::string name;
  ASTNodePtr value;
};

struct DefineExpr {
  SourceLocation loc;
  std::string name;
  std::optional<std::vector<std::string>> params; // function form
  ASTNodePtr value;
};

struct CallExpr {
  SourceLocation loc;
  ASTNodePtr callee;
  std::vector<ASTNodePtr> args;
};

struct VectorExpr {
  SourceLocation loc;
  std::vector<ASTNodePtr> elements;
};

// ---------------------------------------------------------------------------
// ASTNode — the tagged union
// ---------------------------------------------------------------------------
struct ASTNode {
  std::variant<LiteralExpr, VariableExpr, QuoteExpr, LambdaExpr, IfExpr,
               BeginExpr, SetExpr, DefineExpr, CallExpr, VectorExpr>
      node;

  template <typename T>
    requires std::constructible_from<decltype(node), T>
  /*implicit*/ ASTNode(T &&val) : node(std::forward<T>(val)) {}

  ASTNode() = default;

  template <typename Visitor> decltype(auto) visit(Visitor &&v) {
    return std::visit(std::forward<Visitor>(v), node);
  }
  template <typename Visitor> decltype(auto) visit(Visitor &&v) const {
    return std::visit(std::forward<Visitor>(v), node);
  }

  template <typename T> [[nodiscard]] auto is() const -> bool {
    return std::holds_alternative<T>(node);
  }
  template <typename T> [[nodiscard]] auto as() -> T & {
    return std::get<T>(node);
  }
  template <typename T> [[nodiscard]] auto as() const -> T const & {
    return std::get<T>(node);
  }
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------
[[nodiscard]] inline auto makeNodePtr(auto &&...args) -> ASTNodePtr {
  return std::make_unique<ASTNode>(std::forward<decltype(args)>(args)...);
}

} // namespace scheme::ast
