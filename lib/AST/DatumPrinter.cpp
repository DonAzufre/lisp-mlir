#include <Scheme/AST/Datum.h>
#include <format>
#include <llvm/Support/raw_ostream.h>

namespace scheme::datum {

static void printDatumImpl(Datum const &datum, llvm::raw_ostream &os) {
  datum.visit([&](auto const &v) {
    using T = std::decay_t<decltype(v)>;
    if constexpr (std::same_as<T, BooleanDatum>)
      os << (v.value ? "#t" : "#f");
    else if constexpr (std::same_as<T, IntegerDatum>)
      os << v.value;
    else if constexpr (std::same_as<T, FloatDatum>) {
      // Preserve float identity: ensure at least one decimal digit
      auto s = std::format("{}", v.value);
      if (s.find('.') == std::string::npos &&
          s.find('e') == std::string::npos &&
          s.find('E') == std::string::npos) {
        s += ".0";
      }
      os << s;
    } else if constexpr (std::same_as<T, CharacterDatum>) {
      auto ch = v.value;
      if (ch == U' ') os << "#\\space";
      else if (ch == U'\n') os << "#\\newline";
      else if (ch == U'\t') os << "#\\tab";
      else if (ch < 128) os << "#\\" << static_cast<char>(ch);
      else os << std::format("#\\U+{:X}", static_cast<uint32_t>(ch));
    } else if constexpr (std::same_as<T, StringDatum>) {
      os << '"';
      for (char c : v.value) {
        switch (c) {
        case '\\': os << "\\\\"; break;
        case '"':  os << "\\\""; break;
        case '\n': os << "\\n"; break;
        case '\r': os << "\\r"; break;
        case '\t': os << "\\t"; break;
        default:   os << c; break;
        }
      }
      os << '"';
    } else if constexpr (std::same_as<T, SymbolDatum>)
      os << v.name;
    else if constexpr (std::same_as<T, NilDatum>)
      os << "()";
    else if constexpr (std::same_as<T, PairDatum>) {
      os << "(";
      Datum const *cur = &datum;
      bool first = true;
      while (auto const *p = std::get_if<PairDatum>(&cur->value)) {
        if (!first) os << " ";
        first = false;
        if (p->car) printDatumImpl(*p->car, os);
        cur = p->cdr.get();
        if (!cur) break;
      }
      if (cur && !cur->is<NilDatum>()) {
        os << " . ";
        printDatumImpl(*cur, os);
      }
      os << ")";
    } else if constexpr (std::same_as<T, VectorDatum>) {
      os << "#(";
      for (std::size_t i = 0; i < v.elements.size(); ++i) {
        if (i > 0) os << " ";
        if (v.elements[i]) printDatumImpl(*v.elements[i], os);
      }
      os << ")";
    }
  });
}

void printDatum(Datum const &datum, llvm::raw_ostream &os) {
  printDatumImpl(datum, os);
}

} // namespace scheme::datum
