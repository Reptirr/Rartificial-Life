#pragma once

#include <ankerl/unordered_dense.h>

namespace my {
    template<typename Key, typename Value,
             typename Hash = ankerl::unordered_dense::hash<Key>,
             typename KeyEqual = std::equal_to<Key>,
             typename Allocator = std::allocator<std::pair<Key, Value>>>
    using unordered_map = ankerl::unordered_dense::map<Key, Value, Hash, KeyEqual, Allocator>;

    template<typename Key,
         typename Hash = ankerl::unordered_dense::hash<Key>,
         typename KeyEqual = std::equal_to<Key>,
         typename Allocator = std::allocator<Key>>
    using unordered_set = ankerl::unordered_dense::set<Key, Hash, KeyEqual, Allocator>;
}