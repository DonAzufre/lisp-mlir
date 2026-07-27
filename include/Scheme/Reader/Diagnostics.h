#pragma once

#include <format>
#include <llvm/Support/raw_ostream.h>
#include <string>
#include <vector>

#include <Scheme/Reader/SourceLocation.h>

namespace scheme {

enum class DiagLevel : uint8_t { Warning, Error };

struct Diagnostic {
  DiagLevel level;
  SourceLocation location;
  std::string message;
};

class DiagnosticsEngine {
  std::vector<Diagnostic> diags;

public:
  void report(DiagLevel level, SourceLocation loc, std::string msg) {
    diags.push_back({level, loc, std::format("{}:{}: {}", loc.line, loc.column,
                                             std::move(msg))});
  }

  void error(SourceLocation loc, std::string msg) {
    report(DiagLevel::Error, loc, std::move(msg));
  }

  void warn(SourceLocation loc, std::string msg) {
    report(DiagLevel::Warning, loc, std::move(msg));
  }

  [[nodiscard]] auto hasErrors() const -> bool {
    for (auto const &d : diags)
      if (d.level == DiagLevel::Error) return true;
    return false;
  }

  [[nodiscard]] auto count() const -> std::size_t { return diags.size(); }

  void print(llvm::raw_ostream &os) const;
  void clear() { diags.clear(); }
};

} // namespace scheme
