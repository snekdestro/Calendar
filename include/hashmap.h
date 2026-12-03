#ifndef HASHMAP_H
#define HASHMAP_H
#include <stdbool.h>
#include <stdlib.h>
#include <stdint.h>
enum {
    CUTILS_HASHMAP_EMPTY = 0,
    CUTILS_HASHMAP_OCCUPIED = 1,
    CUTILS_HASHMAP_TOMBSTONE = 2,
};
static inline uint64_t cutils_mix(uint64_t h){
    h ^= h >> 33; h *= 0xff51afd7ed558ccdULL;
    h ^= h >> 33; h *= 0xc4ceb9fe1a85ec53ULL;
    h ^= h >> 33;
    return h;
}
//Does what it says. Documentation coming soon!
#define HASHMAP_LINEARPROBING_DECLARE(name, K, V) \
    typedef struct name##_entry{\
        K key;\
        V val;\
        uint8_t state;\
    } name##_entry;\
    typedef struct name\
    {\
        name##_entry* entries;\
        size_t len;\
        size_t occ;\
        size_t cap;\
    } name;\
    void name##_delete(name* m);\
    name* name##_alloc(void);\
    bool name##_insert(name* map, K key, V val);\
    V* name##_get(name* map, K key);\
    bool name##_remove(name* map, K key);\
    name name##_init_size(size_t cap);\
    void name##_destroy(name* m);\
    name name##_init(void);\
    name* name##_alloc_size(size_t cap);

#define HASHMAP_LINEARPROBING_DEFINE(name, K,V, HASH_FUNC, EQ)\
    static inline size_t name##_mixedhash(K key){\
        return cutils_mix(HASH_FUNC(key));\
    }\
    static inline size_t name##_index(name* map, K key){\
        return name##_mixedhash(key) & (map->cap - 1);\
    }\
    static inline size_t name##_index_from_hash(name* m, size_t h){ return h & (m->cap - 1); }\
    name* name##_alloc_size(size_t cap){\
        name* m = malloc(sizeof(name));\
        m->len = 0; \
        m->occ = 0; \
        m->cap = cap; \
        m->entries = calloc(cap, sizeof(name##_entry)); \
        return m; \
    }\
    void name##_destroy(name* m){\
        if(!m){ \
            return; \
        }\
        free(m->entries);\
        m->entries = NULL; \
    } \
    void name##_delete(name* m){\
        if(!m){\
            return;\
        }\
        name##_destroy(m);\
        free(m);\
    }\
    name* name##_alloc(void){\
        return name##_alloc_size(8);\
    }\
    name name##_init_size(size_t cap){\
        name map = {NULL, 0, 0, cap};\
        map.entries = calloc(cap, sizeof(name##_entry)); \
        return map;\
    }\
    name name##_init(void){\
        return name##_init_size(8);\
    }\
    static inline void name##_insert_rehash(name* map, K key, V val){\
        size_t idx = name##_index(map, key);\
        while(map->entries[idx].state){\
            idx = (idx + 1) & (map->cap - 1);\
        }\
        map->entries[idx].state = CUTILS_HASHMAP_OCCUPIED;\
        map->entries[idx].key = key;\
        map->entries[idx].val = val;\
    }\
    static inline void name##_rehash(name* map){\
        size_t newcap = (map->len  << 2 > map->cap) ? (map->cap << 1) : map->cap;\
        name newmap = name##_init_size(newcap);\
        newmap.len = map->len;\
        newmap.occ = map->len;\
        for(size_t i = 0; i < map->cap; ++i){\
            if(map->entries[i].state != CUTILS_HASHMAP_OCCUPIED){ \
                continue;\
            }\
            name##_insert_rehash(&newmap, map->entries[i].key, map->entries[i].val); \
        } \
        free(map->entries); \
        *map = newmap;\
    }\
    bool name##_insert(name* map, K key, V val){\
        if(map->occ >  (map->cap >> 1)){ \
            name##_rehash(map); \
        }\
        size_t idx = name##_index(map, key);\
        size_t firststone = 0; \
        bool foundstone = false; \
        while(map->entries[idx].state){\
            if(map->entries[idx].state == CUTILS_HASHMAP_TOMBSTONE){ \
                if(!foundstone){\
                    foundstone = true; \
                    firststone = idx; \
                }\
            }else if(EQ(map->entries[idx].key, key)){ \
                map->entries[idx].val = val; \
                return false; \
            } \
            idx = (idx + 1) & (map->cap - 1);\
        }\
        \
        if(foundstone){ \
            idx = firststone;\
        }else{\
            map->occ++;\
        }\
        map->entries[idx].state = CUTILS_HASHMAP_OCCUPIED;\
        map->entries[idx].key = key;\
        map->entries[idx].val = val;\
        map->len++; \
        return true; \
    }\
    V* name##_get(name* map, K key){ \
        size_t idx = name##_index(map, key);\
        while(map->entries[idx].state){ \
            if(map->entries[idx].state == CUTILS_HASHMAP_OCCUPIED && EQ(map->entries[idx].key, key)){ \
                return &map->entries[idx].val; \
            } \
            idx = (idx + 1) & (map->cap - 1);\
        }\
        return NULL; \
    } \
    bool name##_remove(name* map, K key){\
        size_t idx = name##_index(map, key);\
        while(map->entries[idx].state){ \
            if(map->entries[idx].state == CUTILS_HASHMAP_OCCUPIED && EQ(map->entries[idx].key, key)){ \
                map->entries[idx].state = CUTILS_HASHMAP_TOMBSTONE;\
                map->len--;\
                return true; \
            }\
            idx = (idx + 1) & (map->cap - 1);\
        }\
        return false; \
    }







#define HASHMAP_LINEARPROBING_IMPL(name, K, V, H, EQ) \
    HASHMAP_LINEARPROBING_DECLARE(name, K, V) \
    HASHMAP_LINEARPROBING_DEFINE(name, K, V, H, EQ)








#endif