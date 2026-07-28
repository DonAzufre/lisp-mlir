#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/SourceLocation.h>
#include <llvm/Support/raw_ostream.h>

namespace scheme {

void DiagnosticsEngine::print(llvm::raw_ostream &os) const {
  constexpr llvm::StringLiteral levelNames[] = {"warning", "error"};
  for (auto const &d : diags) {
    os << levelNames[static_cast<int>(d.level)] << ": "
       << d.location.line << ":" << d.location.column << ": "
       << d.message << "\n";
  }
}

} // namespace scheme
