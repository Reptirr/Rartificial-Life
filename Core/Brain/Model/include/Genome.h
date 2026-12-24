#pragma once

#include <Gen.h>
#include <Protein.h>

struct Genome {
    std::vector<Protein> proteins; // белки: выбрасываются в сеть и при создании компонента он смотрит какие белки рядом, активируя блоки гена

    std::vector<GenBlock> genblocks; // блоки гена, (0) - дефолтный
    bool operator==(const Genome &genome) const = default;
};
