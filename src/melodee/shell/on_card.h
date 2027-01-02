// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Sample Found
// Found OS 1.0.1: whether a file is on the card. Found OS writes, renames and deletes on the card alone, and only reads
// the MPC's internal drive, so anything that changes a file someone else may have put there asks here first. Real paths
// are compared, a link or a ".." followed to where it ends; a path that cannot be read is not on the card.
#pragma once
#include <algorithm>
#include <filesystem>
#include <string>

namespace melodee {

inline bool path_inside(const std::string& path, const std::string& top) {
    if (path.empty() || top.empty()) return false;
    std::error_code error;
    const auto a = std::filesystem::weakly_canonical(path, error);
    if (error) return false;
    const auto b = std::filesystem::weakly_canonical(top, error);
    if (error) return false;
    return std::mismatch(b.begin(), b.end(), a.begin(), a.end()).first == b.end();
}

// `projects`: where projects live, <card>/FoundOS/Projects (ProjectStore::projects_root()); empty with no card.
inline bool path_on_card(const std::string& path, const std::string& projects) {
    return !projects.empty() && path_inside(path, std::filesystem::path(projects).parent_path().parent_path().string());
}

} // namespace melodee
