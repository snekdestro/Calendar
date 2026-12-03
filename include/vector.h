#ifndef VECTOR_H
#define VECTOR_H
#include <stdlib.h>
#include <stdint.h>

#define VECTOR_DECLARE(T) \
    typedef struct Vector_##T{\
        T* arr;\
        size_t length;\
        size_t capacity;\
    }Vector_##T; \
    Vector_##T Vector_##T##_init(void);\
    Vector_##T* Vector_##T##_alloc(void);\
    int Vector_##T##_resize(Vector_##T* vec);\
    int Vector_##T##_shrink(Vector_##T* vec);\
    int Vector_##T##_setcap(Vector_##T* vec, size_t newcap);\
    int Vector_##T##_pushback(Vector_##T* vec, T data);\
    T Vector_##T##_remove(Vector_##T* vec, size_t index);\
    T Vector_##T##_set(Vector_##T* vec, T data, size_t index);\
    T* Vector_##T##_at(Vector_##T* vec, size_t index);\
    void Vector_##T##_deinit(Vector_##T* vec);\
    void Vector_##T##_delete(Vector_##T* vec);

//no longer a complete piece of shit :)
#define VECTOR_DEFINE(T) \
    Vector_##T Vector_##T##_init(void){\
        Vector_##T vec = { NULL, 0, 0 };\
        return vec;\
    }\
    Vector_##T* Vector_##T##_alloc(void){\
        Vector_##T* vec = malloc(sizeof(Vector_##T));\
        if(!vec){\
            return NULL;\
        }\
        *vec = Vector_##T##_init();\
        return vec;\
    }\
    int Vector_##T##_resize(Vector_##T* vec){\
        size_t newcap = vec->capacity ? vec->capacity << 1 : 4;\
        T* temp = realloc(vec->arr, sizeof(T) * newcap);\
        if(!temp){\
            return -1;\
        }\
        vec->capacity = newcap;\
        vec->arr = temp;\
        return 0;\
    }\
    int Vector_##T##_shrink(Vector_##T* vec){\
        if(vec->capacity <= 4){\
            return 0;\
        }\
        size_t newcap = vec->capacity >> 1;\
        T* temp = realloc(vec->arr, sizeof(T) * newcap);\
        if(!temp){\
            return -1;\
        }\
        vec->capacity = newcap;\
        vec->arr = temp;\
        return 0;\
    }\
    int Vector_##T##_setcap(Vector_##T* vec, size_t newcap){\
        if(newcap < vec->length){\
            return -2;\
        }\
        if(newcap == 0){\
            free(vec->arr);\
            vec->arr = NULL;\
            vec->capacity = 0;\
            return 0;\
        }\
        T* temp = realloc(vec->arr, newcap * sizeof(T));\
        if(!temp){\
            return -1;\
        }\
        vec->capacity = newcap;\
        vec->arr = temp;\
        return 0;\
    }\
    int Vector_##T##_pushback(Vector_##T* vec, T data){\
        if(vec->capacity == vec->length){\
            if(Vector_##T##_resize(vec)){\
                return -1;\
            }\
        }\
        vec->arr[vec->length++] = data;\
        return 0;\
    }\
    T Vector_##T##_remove(Vector_##T* vec, size_t index){\
        T ret = vec->arr[index];\
        for(size_t i = index + 1; i < vec->length; ++i){\
            vec->arr[i - 1] = vec->arr[i];\
        }\
        vec->length--;\
        if(vec->length < (vec->capacity >> 2)){\
            Vector_##T##_shrink(vec);\
        }\
        return ret;\
    }\
    T Vector_##T##_set(Vector_##T* vec, T data, size_t index){\
        T ret = vec->arr[index];\
        vec->arr[index] = data;\
        return ret;\
    }\
    T* Vector_##T##_at(Vector_##T* vec, size_t index){\
        return vec->arr + index;\
    }\
    void Vector_##T##_deinit(Vector_##T* vec){\
        if(!vec){\
            return;\
        }\
        free(vec->arr);\
        vec->arr = NULL;\
        vec->length = 0;\
        vec->capacity = 0;\
    }\
    void Vector_##T##_delete(Vector_##T* vec){\
        if(!vec){\
            return;\
        }\
        free(vec->arr);\
        free(vec);\
    }

#endif