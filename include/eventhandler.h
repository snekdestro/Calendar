#ifndef EVENTHANDLER_H
#define EVENTHANDLER_H


#include <stdbool.h>
#include <time.h>
#include <stdint.h>
#include <hashmap.h>
#include <vector.h>
#include <stdio.h>



typedef struct tm tm;

typedef struct event{
    char* name;
    char* description;
    time_t start;
    time_t end;
}event;
 

event event_init(char* n, char* des, time_t s, time_t e);
bool intersect(const event* a, const event* b);

static inline bool eq(uint32_t a, uint32_t b){
    return a == b;
}

static inline uint32_t hash_uint32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x85ebca6b;
    x ^= x >> 13;
    x *= 0xc2b2ae35;
    x ^= x >> 16;
    return x;
}
VECTOR_DECLARE(event);
HASHMAP_LINEARPROBING_DECLARE(eventmap, uint32_t, Vector_event);


event remove_event(eventmap* map, uint32_t day, size_t idx);
int add_check(eventmap* map, uint32_t day, event* event);
int add_nocheck(eventmap* map, uint32_t day, event* event);
uint32_t key_from_tm(tm* time);
uint32_t key_from_ymd(int year, int month, int day);
void unpack_key(uint32_t bits, struct tm* out);
int weekday_from_key(uint32_t bits);
void print_event(event* ev);


#endif