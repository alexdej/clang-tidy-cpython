#pragma once
#include <clang-tidy/ClangTidyCheck.h>

namespace clang_tidy_cpython {

/// Validates PyMethodDef tables:
/// - Callback signature matches ml_flags (METH_VARARGS, METH_KEYWORDS, etc.)
/// - Table is NULL-terminated
class MethodDefCheck : public clang::tidy::ClangTidyCheck {
public:
  MethodDefCheck(clang::StringRef Name, clang::tidy::ClangTidyContext *Context)
      : ClangTidyCheck(Name, Context) {}

  void registerMatchers(clang::ast_matchers::MatchFinder *Finder) override;
  void check(const clang::ast_matchers::MatchFinder::MatchResult &Result) override;
};

} // namespace clang_tidy_cpython
