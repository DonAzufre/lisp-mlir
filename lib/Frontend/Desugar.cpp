#include <Scheme/Frontend/Desugar.h>
#include <format>

namespace scheme::frontend {

using namespace ast;

// ---------------------------------------------------------------------------
// Helpers — all return unique_ptr<ASTNode>
// ---------------------------------------------------------------------------
static auto makeSym(SourceLocation loc, std::string name) -> ASTNodePtr {
  return makeNodePtr(VariableExpr{loc, std::move(name)});
}
static auto makeBool(SourceLocation loc, bool v) -> ASTNodePtr {
  return makeNodePtr(LiteralExpr{loc, v});
}
static auto makeVoid(SourceLocation loc) -> ASTNodePtr {
  return makeNodePtr(LiteralExpr{loc, std::monostate{}});
}
static auto makeIf(SourceLocation loc, ASTNodePtr test, ASTNodePtr cons,
                   ASTNodePtr alt) -> ASTNodePtr {
  return makeNodePtr(
      IfExpr{loc, std::move(test), std::move(cons), std::move(alt)});
}
static auto makeBegin(SourceLocation loc,
                      std::vector<ASTNodePtr> exprs) -> ASTNodePtr {
  return makeNodePtr(BeginExpr{loc, std::move(exprs)});
}
static auto makeLambda(SourceLocation loc, std::vector<std::string> params,
                       std::vector<ASTNodePtr> body) -> ASTNodePtr {
  return makeNodePtr(LambdaExpr{loc, std::move(params), std::nullopt,
                                std::move(body)});
}
static auto makeCall(SourceLocation loc, ASTNodePtr callee,
                     std::vector<ASTNodePtr> args) -> ASTNodePtr {
  return makeNodePtr(
      CallExpr{loc, std::move(callee), std::move(args)});
}
static auto freshSym(SourceLocation loc) -> std::string {
  static int counter = 0;
  return std::format("_t{}", ++counter);
}

static auto getLoc(ASTNodePtr const &node) -> SourceLocation {
  return node->visit([](auto const &n) { return n.loc; });
}

// ---------------------------------------------------------------------------
// Recursive desugar of a single node
// ---------------------------------------------------------------------------
static void desugarRec(ASTNodePtr &node, DiagnosticsEngine &diags);

static void desugarRec(ASTNodePtr &node, DiagnosticsEngine &diags) {
  if (!node) return;
  auto loc = getLoc(node);

  // First, recursively desugar children
  node->visit([&](auto &n) {
    using T = std::decay_t<decltype(n)>;
    if constexpr (std::same_as<T, LambdaExpr>) {
      for (auto &b : n.body) desugarRec(b, diags);
    } else if constexpr (std::same_as<T, IfExpr>) {
      desugarRec(n.test, diags);
      desugarRec(n.consequent, diags);
      if (n.alternate) desugarRec(n.alternate, diags);
    } else if constexpr (std::same_as<T, BeginExpr>) {
      for (auto &e : n.exprs) desugarRec(e, diags);
    } else if constexpr (std::same_as<T, SetExpr>) {
      desugarRec(n.value, diags);
    } else if constexpr (std::same_as<T, DefineExpr>) {
      desugarRec(n.value, diags);
    } else if constexpr (std::same_as<T, CallExpr>) {
      desugarRec(n.callee, diags);
      for (auto &a : n.args) desugarRec(a, diags);
    }
  });

  // Check if this is a CallExpr with a derived-syntax keyword head
  auto *call = std::get_if<CallExpr>(&node->node);
  if (!call || !call->callee || !call->callee->is<VariableExpr>()) return;

  auto const &kw = call->callee->as<VariableExpr>().name;
  auto args = std::move(call->args);

  if (kw == "cond") {
    if (args.empty()) { diags.error(loc, "cond: expected at least one clause"); return; }
    ASTNodePtr result = makeVoid(loc);
    for (auto it = args.rbegin(); it != args.rend(); ++it) {
      if (auto *cl = std::get_if<CallExpr>(&(*it)->node)) {
        auto test = std::move(cl->callee);
        auto sz = cl->args.size();
        if (test && test->is<VariableExpr>() &&
            test->as<VariableExpr>().name == "else") {
          if (sz == 1) result = std::move(cl->args[0]);
          else { result = makeBegin(getLoc(*it), std::move(cl->args)); }
        } else {
          ASTNodePtr cons;
          if (sz == 1) cons = std::move(cl->args[0]);
          else cons = makeBegin(getLoc(*it), std::move(cl->args));
          result = makeIf(loc, std::move(test), std::move(cons),
                          std::move(result));
        }
      } else {
        diags.error(getLoc(*it), "cond: invalid clause");
      }
    }
    node = std::move(result);
    desugarRec(node, diags);
    return;
  }

  if (kw == "and") {
    if (args.empty()) { node = makeBool(loc, true); return; }
    ASTNodePtr result = makeBool(loc, true);
    for (auto it = args.rbegin(); it != args.rend(); ++it) {
      result = makeIf(loc, std::move(*it), std::move(result),
                      makeBool(loc, false));
    }
    node = std::move(result);
    desugarRec(node, diags);
    return;
  }

  if (kw == "or") {
    if (args.empty()) { node = makeBool(loc, false); return; }
    ASTNodePtr result = makeBool(loc, false);
    for (auto it = args.rbegin(); it != args.rend(); ++it) {
      auto tmp = freshSym(loc);
      auto tmpSym = makeSym(loc, tmp);
      auto innerIf = makeIf(loc, makeSym(loc, tmp), makeSym(loc, tmp),
                            std::move(result));
      std::vector<ASTNodePtr> body;
      body.push_back(std::move(innerIf));
      auto lam = makeLambda(loc, {tmp}, std::move(body));
      std::vector<ASTNodePtr> callArgs;
      callArgs.push_back(std::move(*it));
      result = makeCall(loc, std::move(lam), std::move(callArgs));
    }
    node = std::move(result);
    desugarRec(node, diags);
    return;
  }

  if (kw == "when") {
    if (args.empty()) { diags.error(loc, "when: expected test"); return; }
    auto test = std::move(args[0]);
    std::vector<ASTNodePtr> body;
    for (std::size_t i = 1; i < args.size(); ++i) body.push_back(std::move(args[i]));
    auto cons = body.empty()     ? makeVoid(loc)
                : body.size() == 1 ? std::move(body[0])
                                   : makeBegin(loc, std::move(body));
    node = makeIf(loc, std::move(test), std::move(cons), makeBool(loc, false));
    desugarRec(node, diags);
    return;
  }

  if (kw == "unless") {
    if (args.empty()) { diags.error(loc, "unless: expected test"); return; }
    auto test = std::move(args[0]);
    std::vector<ASTNodePtr> body;
    for (std::size_t i = 1; i < args.size(); ++i) body.push_back(std::move(args[i]));
    auto cons = body.empty()     ? makeVoid(loc)
                : body.size() == 1 ? std::move(body[0])
                                   : makeBegin(loc, std::move(body));
    node = makeIf(loc, std::move(test), makeBool(loc, false), std::move(cons));
    desugarRec(node, diags);
    return;
  }
}

// ---------------------------------------------------------------------------
// Top-level desugar
// ---------------------------------------------------------------------------
auto desugar(std::vector<ASTNode> &ast, DiagnosticsEngine &diags) -> bool {
  for (auto &node : ast) {
    auto ptr = std::make_unique<ASTNode>(std::move(node));
    desugarRec(ptr, diags);
    node = std::move(*ptr);
  }
  return !diags.hasErrors();
}

} // namespace scheme::frontend
