#pragma once

#include "SearchPath/ISearchPath.h"
#include "Zone/Zone.h"

namespace external_model_surfs
{
    [[nodiscard]] bool Load(const Zone& zone, ISearchPath& searchPath);
} // namespace external_model_surfs
