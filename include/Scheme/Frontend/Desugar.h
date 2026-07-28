#pragma once

#include <Scheme/AST/ASTNodes.h>
#include <Scheme/Reader/Diagnostics.h>
#include <vector>

namespace scheme::frontend {

/// Expand derived syntax forms into core AST.
/// Returns false if errors were reported.
[[nodiscard]] auto desugar(std::vector<ast::ASTNode> &ast,
                           DiagnosticsEngine &diags) -> bool;

} // namespace scheme::frontend
