#pragma once

#include <BrainComponent.h>
#include <Storage.h>
#include <Uuid.h>

#include <cstdint>
#include <unordered_map>
#include <vector>

class Dendrite;

class BrainMap {
    struct Cell {
        std::int64_t x;
        std::int64_t y;

        bool operator==(const Cell& other) const noexcept {
            return x == other.x && y == other.y;
        }
    };

    struct CellHash {
        std::size_t operator()(const Cell& cell) const noexcept {
            const auto h1 = std::hash<std::int64_t>{}(cell.x);
            const auto h2 = std::hash<std::int64_t>{}(cell.y);

            return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
        }
    };

    Storage* storage_;
    double cell_size_;

    // ячейка -> идентификаторы дендритов
    my::unordered_map<Cell, std::vector<Uuid>, CellHash> cells_;

    // айди дендрита -> его ячейка
    my::unordered_map<Uuid, Cell, UuidHash> cell_by_id_;

    Cell cellOf(BrainPoint p) const;

    void removeFromBucket(const Cell& cell, const Uuid& id);

public:
    explicit BrainMap(Storage* storage, double cell_size = 1.0);

    void rebuildDendriteIndex();
    void updateDendrite(const Uuid& id);
    void eraseDendrite(const Uuid& id);

    std::vector<Uuid> searchDendrite(BrainPoint from, double r) const;

    /// первый дендрит в квадрате радиуса r (тот же порядок обхода, что и у searchDendrite), без аллокаций
    Dendrite *firstDendriteNear(BrainPoint from, double r) const;
};