/**
 * Hooks that run in every wait of the code under test, see wait_hook.h
 *
 * @par
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 */

#include "wait_hook.h"
#include <algorithm>
#include <atomic>
#include <mutex>
#include <vector>

namespace
{
    // A hook may install no further hook, but it may reach a wait (recursive lock)
    std::recursive_mutex hooksLock;
    std::vector<const WaitHook::Function*> hooks;
    // Without hooks a wait costs no lock, the KNX tests call elapsed() very often
    std::atomic<size_t> hookCount{0};
} // namespace

WaitHook::WaitHook(Function function)
        : hook(std::move(function))
{
    std::lock_guard<std::recursive_mutex> guard(hooksLock);
    hooks.push_back(&hook);
    hookCount.store(hooks.size());
}

WaitHook::~WaitHook()
{
    std::lock_guard<std::recursive_mutex> guard(hooksLock);
    hooks.erase(std::remove(hooks.begin(), hooks.end(), &hook), hooks.end());
    hookCount.store(hooks.size());
}

bool runWaitHooks()
{
    if (hookCount.load() == 0)
    {
        return false;
    }
    std::lock_guard<std::recursive_mutex> guard(hooksLock);
    bool acted = false;
    for (const auto* function: hooks)
    {
        if ((*function)(acted))
        {
            acted = true;
        }
    }
    return acted;
}
