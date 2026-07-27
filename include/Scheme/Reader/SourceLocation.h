#pragma once

#include <cstddef>
#include <string>

namespace scheme {

struct SourceLocation {
  std::size_t byteOffset = 0; // offset from start of source buffer
  std::size_t length = 0;     // span length in bytes
  unsigned line = 1;          // 1-based line number
  unsigned column = 1;        // 1-based column number

  [[nodiscard]] auto endOffset() const -> std::size_t {
    return byteOffset + length;
  }
};

/// Format: "line:column"
[[nodiscard]] auto formatLocation(SourceLocation loc) -> std::string;

} // namespace scheme
