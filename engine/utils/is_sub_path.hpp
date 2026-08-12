#pragma once
#include <filesystem>

namespace fs = std::filesystem;

bool is_sub_path(const fs::path& base, const fs::path& child) {
    try {
        fs::path canonical_base = fs::canonical(base);
        fs::path canonical_child = fs::weakly_canonical(child);

        fs::path rel = fs::relative(canonical_child, canonical_base);

        if (rel.empty() || rel.string().find("..") == 0) {
            return false; 
        }

        return true;
    } catch (const fs::filesystem_error& e) {
        return false; 
    }
}