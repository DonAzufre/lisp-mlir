#include <Scheme/Reader/SourceLocation.h>
#include <format>

namespace scheme {

auto formatLocation(SourceLocation loc) -> std::string {
  return std::format("{}:{}", loc.line, loc.column);
}

} // namespace scheme
