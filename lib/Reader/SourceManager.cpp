#include <Scheme/Reader/SourceManager.h>
#include <llvm/Support/ErrorOr.h>
#include <llvm/Support/raw_ostream.h>

namespace scheme {

auto SourceManager::open(llvm::StringRef path) -> std::optional<SourceManager> {
  auto bufOr = llvm::MemoryBuffer::getFile(path);
  if (!bufOr) return std::nullopt;
  return SourceManager(std::move(*bufOr));
}

auto SourceManager::offsetToLineCol(std::size_t offset) const
    -> std::pair<unsigned, unsigned> {
  unsigned line = 1;
  unsigned col = 1;
  auto txt = text();
  for (std::size_t i = 0; i < offset && i < txt.size(); ++i) {
    if (txt[i] == '\n') {
      ++line;
      col = 1;
    } else {
      ++col;
    }
  }
  return {line, col};
}

void SourceManager::printLocation(llvm::raw_ostream &os,
                                  SourceLocation loc) const {
  auto [line, col] = offsetToLineCol(loc.byteOffset);
  os << filename() << ":" << line << ":" << col;
}

} // namespace scheme
