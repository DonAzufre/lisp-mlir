#include <Scheme/AST/ASTPrinter.h>
#include <Scheme/AST/DatumReader.h>
#include <Scheme/AST/ExprParser.h>
#include <Scheme/Reader/Diagnostics.h>
#include <Scheme/Reader/SourceManager.h>
#include <Scheme/Reader/Tokenizer.h>
#include <Scheme/Support/Init.h>
#include <llvm/Support/CommandLine.h>
#include <llvm/Support/InitLLVM.h>
#include <llvm/Support/raw_ostream.h>
#include <mlir/IR/MLIRContext.h>

namespace cl = llvm::cl;

static cl::opt<std::string> Action(cl::Positional, cl::desc("action"),
                                    cl::init("run"));
static cl::opt<std::string> InputFilename(cl::Positional,
                                          cl::desc("<input.scm>"),
                                          cl::init(""));

auto main(int argc, char **argv) -> int {
  llvm::InitLLVM x(argc, argv);
  cl::ParseCommandLineOptions(argc, argv, "Scheme Compiler (schemec)\n");

  if (Action == "emit-ast") {
    if (InputFilename.empty()) {
      llvm::errs() << "error: no input file\n";
      return 1;
    }
    auto sm = scheme::SourceManager::open(InputFilename);
    if (!sm) {
      llvm::errs() << "error: cannot open " << InputFilename << "\n";
      return 1;
    }
    scheme::DiagnosticsEngine diags;
    scheme::Tokenizer tokenizer(sm->text(), diags);
    auto tokens = tokenizer.tokenize();

    // Phase 1: tokens → datums
    scheme::datum::DatumReader datumReader(tokens, diags);
    auto datums = datumReader.readAll();

    if (diags.hasErrors()) {
      diags.print(llvm::errs());
      return 1;
    }

    // Phase 2: datums → expression AST
    scheme::ast::ExprParser exprParser(diags);
    auto ast = exprParser.parseTopLevel(datums);

    if (diags.hasErrors()) {
      diags.print(llvm::errs());
      return 1;
    }

    scheme::ast::ASTPrinter printer(llvm::outs());
    printer.print(ast);
    return 0;
  }

  // Default: M0 behavior — register dialects and exit
  mlir::MLIRContext context;
  scheme::registerAllSchemeDialects(context);
  llvm::outs() << "schemec: dialects registered.\n";
}
