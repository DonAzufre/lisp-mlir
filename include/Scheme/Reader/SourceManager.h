#pragma once

#include <Scheme/Reader/SourceLocation.h>
#include <llvm/Support/MemoryBuffer.h>
#include <memory>
#include <string>

namespace scheme {

class SourceManager {
  std::unique_ptr<llvm::MemoryBuffer> buffer;

  explicit SourceManager(std::unique_ptr<llvm::MemoryBuffer> buf)
      : buffer(std::move(buf)) {}

public:
  /// Open a Scheme source file, returning a SourceManager on success.
  [[nodiscard]] static auto open(llvm::StringRef path)
      -> std::optional<SourceManager>;

  /// Return the source text owned by this manager.
  [[nodiscard]] auto text() const -> llvm::StringRef {
    return buffer->getBuffer();
  }

  /// Return the file path.
  [[nodiscard]] auto filename() const -> llvm::StringRef {
    return buffer->getBufferIdentifier();
  }

  /// Compute 1-based line and column from a byte offset.
  /// Returns {line, column}.
  [[nodiscard]] auto offsetToLineCol(std::size_t offset) const
      -> std::pair<unsigned, unsigned>;

  /// Print a source location with context to a raw_ostream.
  void printLocation(llvm::raw_ostream &os, SourceLocation loc) const;
};

} // namespace scheme
