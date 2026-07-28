#include <Scheme/AST/ASTNodes.h>
#include <format>

namespace scheme::ast {

[[nodiscard]] auto literalToString(LiteralValue const &val) -> std::string {
  return std::visit(
      []<typename T>(T const &v) -> std::string {
        if constexpr (std::same_as<T, bool>) {
          return v ? "#t" : "#f";
        } else if constexpr (std::same_as<T, std::string>) {
          return std::format("\"{}\"", v);
        } else if constexpr (std::same_as<T, std::int64_t>) {
          return std::to_string(v);
        } else if constexpr (std::same_as<T, double>) {
          auto s = std::format("{}", v);
          if (s.find('.') == std::string::npos &&
              s.find('e') == std::string::npos &&
              s.find('E') == std::string::npos) {
            s += ".0";
          }
          return s;
        } else if constexpr (std::same_as<T, char32_t>) {
          if (v == U' ') return "#\\space";
          if (v == U'\n') return "#\\newline";
          if (v == U'\t') return "#\\tab";
          if (v < 128) return std::format("#\\{}", static_cast<char>(v));
          return std::format("#\\U+{:X}", static_cast<uint32_t>(v));
        } else {
          return "()";
        }
      },
      val);
}

} // namespace scheme::ast
