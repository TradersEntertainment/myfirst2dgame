// st_validate.cpp - Owner: M1. STUB (ARCH).
#include "st_validate.h"

#include <vector>

#include "st_catalog.h"

namespace st {

ValidationReport validate_chapter(const Chapter&, const Catalog&) {
    ValidationReport r;
    r.warnings.push_back("validator not implemented yet (M1 stub)");
    return r;
}

ValidationReport validate_catalog(const Catalog&) { return ValidationReport{}; }

bool expr_is_time_only(const Chapter&, ExprId) { return false; }

std::vector<bool> reachable_nodes(const Chapter& chapter, Index, Who, const std::vector<bool>*) {
    return std::vector<bool>(chapter.nodes.size(), false);
}

}  // namespace st
