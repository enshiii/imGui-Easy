#include "IrunaHooks.h"
#include "And64InlineHook/And64InlineHook.hpp"

bool iruna_hook_function(void *target, void *replace, void **orig) {
#if defined(__aarch64__)
    if (target == nullptr || replace == nullptr) {
        return false;
    }
    A64HookFunction(target, replace, orig);
    return orig == nullptr || *orig != nullptr;
#else
    (void)target;
    (void)replace;
    (void)orig;
    return false;
#endif
}
