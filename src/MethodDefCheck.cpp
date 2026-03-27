#include "MethodDefCheck.h"
#include <clang/AST/ASTContext.h>
#include <clang/ASTMatchers/ASTMatchFinder.h>

using namespace clang::ast_matchers;

namespace clang_tidy_cpython {

// PyMethodDef flags from Python's methodobject.h
enum {
  PY_METH_VARARGS = 0x0001,
  PY_METH_KEYWORDS = 0x0002,
  PY_METH_NOARGS = 0x0004,
  PY_METH_O = 0x0008,
};

void MethodDefCheck::registerMatchers(MatchFinder *Finder) {
  // Match arrays of PyMethodDef initializers
  Finder->addMatcher(
      varDecl(hasType(constantArrayType(hasElementType(
                  recordType(hasDeclaration(recordDecl(hasName("PyMethodDef"))))))))
          .bind("method_table"),
      this);
}

void MethodDefCheck::check(const MatchFinder::MatchResult &Result) {
  const auto *Table = Result.Nodes.getNodeAs<clang::VarDecl>("method_table");
  if (!Table)
    return;

  const auto *Init = Table->getInit();
  if (!Init)
    return;

  const auto *InitList = clang::dyn_cast<clang::InitListExpr>(Init);
  if (!InitList)
    return;

  unsigned NumInits = InitList->getNumInits();
  if (NumInits == 0)
    return;

  // Check for NULL sentinel at the end of the table.
  // The last element should be {NULL, NULL, 0, NULL} or {0}.
  const auto *LastInit = InitList->getInit(NumInits - 1);
  if (const auto *LastEntry =
          clang::dyn_cast<clang::InitListExpr>(LastInit)) {
    bool IsSentinel = false;
    if (LastEntry->getNumInits() == 0) {
      IsSentinel = true; // empty {} initializer
    } else if (LastEntry->getNumInits() >= 1) {
      // Check if the first field (ml_name) is NULL/0
      const auto *FirstField = LastEntry->getInit(0)->IgnoreParenImpCasts();
      if (const auto *IntLit =
              clang::dyn_cast<clang::IntegerLiteral>(FirstField)) {
        IsSentinel = IntLit->getValue() == 0;
      } else if (clang::isa<clang::GNUNullExpr>(FirstField)) {
        IsSentinel = true;
      }
      // Also check for CStyleCastExpr to (void*)0 i.e. NULL macro
      if (const auto *Cast =
              clang::dyn_cast<clang::CStyleCastExpr>(FirstField)) {
        if (const auto *Inner = clang::dyn_cast<clang::IntegerLiteral>(
                Cast->getSubExpr()->IgnoreParenImpCasts())) {
          IsSentinel = Inner->getValue() == 0;
        }
      }
    }
    if (!IsSentinel) {
      diag(Table->getLocation(),
           "PyMethodDef table %0 is missing a NULL sentinel entry")
          << Table->getName();
    }
  }

  // Check each non-sentinel entry for flag/signature mismatches.
  for (unsigned I = 0; I < NumInits - 1; ++I) {
    const auto *Entry =
        clang::dyn_cast<clang::InitListExpr>(InitList->getInit(I));
    if (!Entry || Entry->getNumInits() < 3)
      continue;

    // Field 1 (ml_meth): the callback, usually cast to PyCFunction
    const auto *MethExpr = Entry->getInit(1)->IgnoreParenImpCasts();

    // Field 2 (ml_flags): integer flags
    const auto *FlagsExpr = Entry->getInit(2)->IgnoreParenImpCasts();

    // Try to evaluate flags as a constant
    clang::Expr::EvalResult FlagsResult;
    if (!FlagsExpr->EvaluateAsInt(FlagsResult, *Result.Context))
      continue;
    int64_t Flags = FlagsResult.Val.getInt().getExtValue();

    // Strip the cast on the callback to get the underlying function
    const auto *CallbackExpr = MethExpr;
    while (const auto *Cast =
               clang::dyn_cast<clang::CastExpr>(CallbackExpr)) {
      CallbackExpr = Cast->getSubExpr()->IgnoreParenImpCasts();
    }

    const auto *DeclRef =
        clang::dyn_cast<clang::DeclRefExpr>(CallbackExpr);
    if (!DeclRef)
      continue;

    const auto *Func =
        clang::dyn_cast<clang::FunctionDecl>(DeclRef->getDecl());
    if (!Func)
      continue;

    unsigned NumParams = Func->getNumParams();
    unsigned ExpectedParams;
    const char *ExpectedSig;

    if (Flags & PY_METH_KEYWORDS) {
      ExpectedParams = 3; // (self, args, kwargs)
      ExpectedSig = "PyObject *(PyObject *, PyObject *, PyObject *)";
    } else if (Flags & PY_METH_NOARGS) {
      ExpectedParams = 2; // (self, Py_None) - but signature is (self, unused)
      ExpectedSig = "PyObject *(PyObject *, PyObject *)";
    } else if (Flags & PY_METH_O) {
      ExpectedParams = 2; // (self, arg)
      ExpectedSig = "PyObject *(PyObject *, PyObject *)";
    } else {
      // METH_VARARGS (default)
      ExpectedParams = 2; // (self, args)
      ExpectedSig = "PyObject *(PyObject *, PyObject *)";
    }

    if (NumParams != ExpectedParams) {
      diag(Entry->getBeginLoc(),
           "callback %0 has %1 parameter(s) but ml_flags implies %2; "
           "expected signature: %3")
          << Func->getName() << NumParams << ExpectedParams << ExpectedSig;
      diag(Func->getLocation(), "callback declared here",
           clang::DiagnosticIDs::Note);
    }
  }
}

} // namespace clang_tidy_cpython
