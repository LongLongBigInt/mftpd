#pragma once

bool is_in(const auto &item, const auto &candidates) {
    for (auto &&c : candidates) {
        if (item == c) return true;
    }
    return false;
}