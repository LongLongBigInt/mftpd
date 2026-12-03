#pragma once

namespace p3
{

namespace utils
{

inline bool in(auto &&item, auto &&candidates)
{
    for (auto &&c : candidates)
    {
        if (item == c) return true;
    }
    return false;
}

}

}
