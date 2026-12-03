#include "eventhandler.h"
#include <stdlib.h>
#include <string.h>



VECTOR_DEFINE(event);
HASHMAP_LINEARPROBING_DEFINE(eventmap, uint32_t, Vector_event, hash_uint32, eq);


event event_init(char* n, char* des, time_t s, time_t e){
    event ev = {n,des, s,e};
    return ev;
}

bool intersect(const event* a, const event* b){
    return a->start < b->end && b->start < a->end;
}

void print_event(event* ev){
    printf("%s\n%s\n",ev->name,ev->description);
    tm* local_start = localtime(&(ev->start));
    printf("Starts at: %02d:%02d\n", local_start->tm_hour,local_start->tm_min);
    tm* local_end = localtime(&(ev->end));
    printf("Ends at: %02d:%02d\n", local_end->tm_hour,local_end->tm_min);
}
uint32_t key_from_tm(tm* time){
    uint32_t bits = 0;
    //first 5 are day
    bits |= time->tm_mday;
    //next 4 are month
    bits |= (uint32_t)(time->tm_mon) << 5U;
    //everything else is year
    bits |= (uint32_t)(time->tm_year) << 9U;
    return bits;
}
//expects year as offset from 1900 (real year - 1900)
uint32_t key_from_ymd(int year, int month, int day){
    uint32_t bits = 0;
    bits |= (uint32_t)(day);
    bits |= (uint32_t)(month) << 5;
    bits |= (uint32_t)(year) << 9;
    return bits;
}
void unpack_key(uint32_t bits, struct tm* out){
    *out = (struct tm){0};
    out->tm_mday =  bits        & 0x1F;
    out->tm_mon  = (bits >> 5)  & 0x0F;
    out->tm_year = (bits >> 9)  & 0x7FFFFF;
}
// Returns 0 = Sunday, 1 = Monday, ..., 6 = Saturday (matches struct tm's tm_wday)
int weekday_from_key(uint32_t bits) {
    int d =  bits        & 0x1F;          // 1–31
    int m = ((bits >> 5) & 0x0F) + 1;     // Convert 0–11 (tm_mon) to 1–12
    int y = ((bits >> 9) & 0x7FFFFF) + 1900; // Full year (e.g., 2026)

    static const int t[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) {
        y -= 1;
    }
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}
int add_check(eventmap* map, uint32_t ymd, event* event){
    Vector_event* vec = eventmap_get(map, ymd);
    if(!vec){
        Vector_event stack = Vector_event_init();
        int res = Vector_event_pushback(&stack, *event);
        eventmap_insert(map,ymd,stack);
        return res;
    }else{
        for(int i = 0; i < vec->length; i++){
            if(intersect(&vec->arr[i], event)){
                return 1; //let the caller handle failure intersections :)
            }
        }
        return Vector_event_pushback(vec, *event);
    }
}
int add_nocheck(eventmap* map, uint32_t ymd, event* event){
    Vector_event* vec = eventmap_get(map, ymd);
    if(!vec){
        Vector_event stack = Vector_event_init();
        int res = Vector_event_pushback(&stack, *event);
        eventmap_insert(map,ymd,stack);
        return res;
    }else{
        return Vector_event_pushback(vec, *event);
    }
}

event remove_event(eventmap* map, uint32_t day, size_t idx){
    Vector_event* vec = eventmap_get(map, day); //just assume the caller isn't stupid, okay!
    event rem = Vector_event_remove(vec,idx);
    if(vec->length == 0){
        eventmap_remove(map, day);
    }
    return rem;
}
