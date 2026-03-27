#include "MethodDefCheck.h"
#include <clang-tidy/ClangTidyModule.h>
#include <clang-tidy/ClangTidyModuleRegistry.h>

namespace clang_tidy_cpython {

class CPythonModule : public clang::tidy::ClangTidyModule {
public:
  void addCheckFactories(
      clang::tidy::ClangTidyCheckFactories &CheckFactories) override {
    CheckFactories.registerCheck<MethodDefCheck>("cpython-method-def");
  }
};

} // namespace clang_tidy_cpython

static clang::tidy::ClangTidyModuleRegistry::Add<
    clang_tidy_cpython::CPythonModule>
    X("cpython", "Checks for correct usage of the CPython C API.");

volatile int CPythonModuleAnchorSource = 0;
