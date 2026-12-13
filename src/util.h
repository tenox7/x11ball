/* util.h - memory, lists, strings, min and max, file data. ANSI C89. */

#ifndef UTIL_H
#define UTIL_H

#include "config.h"

/* Memory. These stop the program when there is no memory. xcalloc gives
   zeroed memory, as C++ value initialization ({}) does. */
void *xmalloc(size_t size);
void *xcalloc(size_t size);
void *xrealloc(void *ptr, size_t size);
char *xstrdup(const char *str);

/* Strings. */
int str_icmp(const char *a, const char *b);
void str_lower(char *str);
void str_upper(char *str);

/* A list of pointers, for std::vector<T*>. */
typedef struct ptrvec
{
	void **items;
	int count;
	int cap;
} ptrvec;

void ptrvec_init(ptrvec *vec);
void ptrvec_free(ptrvec *vec);
void ptrvec_clear(ptrvec *vec);
void ptrvec_push(ptrvec *vec, void *item);
void ptrvec_insert(ptrvec *vec, int index, void *item);
void ptrvec_erase(ptrvec *vec, int index);
int ptrvec_find(const ptrvec *vec, const void *item);
int ptrvec_remove(ptrvec *vec, const void *item);

/* Stable sort of a pointer array. less(a, b) is true when a goes before b. */
void sort_ptrs(void **items, int count, int (*less)(const void *a, const void *b));

/* std::min, std::max and Clamp. */
int min_i(int a, int b);
int max_i(int a, int b);
int clamp_i(int n, int lower, int upper);
float min_f(float a, float b);
float max_f(float a, float b);
float clamp_f(float n, float lower, float upper);
double min_d(double a, double b);
double max_d(double a, double b);
int sign_f(float val);
int sign_i(int val);

/* Random numbers. Our own generator, the same on every host: the one of
   macOS rand() (Park-Miller, seed 1 at start). The C library rand() differs
   from host to host (VMS, old Unix with RAND_MAX 32767). Use these, never
   rand(). */
#define RAND_INT_MAX 0x7fffffffL
void rand_seed(unsigned long seed);
long rand_int(void);
float rand_float(void); /* RandFloat: 0 to 1 */

/* Little-endian file data. Read file data with these, never with a struct:
   the hosts differ in byte order, struct padding and float format. */
u16 rd_u16le(const u8 *ptr);
i16 rd_i16le(const u8 *ptr);
u32 rd_u32le(const u8 *ptr);
i32 rd_i32le(const u8 *ptr);
/* An IEEE single float in the file, as a float of the host (VAX too). */
float rd_f32le(const u8 *ptr);

#endif
