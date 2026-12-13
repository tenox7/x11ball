/* util.c - memory, lists, strings, min and max, file data. ANSI C89. */

#include "util.h"
#include <ctype.h>
#include <float.h>

static void out_of_memory(void)
{
	fprintf(stderr, "X11BALL: out of memory\n");
	exit(EXIT_FAILURE);
}

void *xmalloc(size_t size)
{
	void *ptr = malloc(size ? size : 1);
	if (!ptr)
		out_of_memory();
	return ptr;
}

void *xcalloc(size_t size)
{
	void *ptr = calloc(1, size ? size : 1);
	if (!ptr)
		out_of_memory();
	return ptr;
}

void *xrealloc(void *ptr, size_t size)
{
	void *res = ptr ? realloc(ptr, size ? size : 1) : malloc(size ? size : 1);
	if (!res)
		out_of_memory();
	return res;
}

char *xstrdup(const char *str)
{
	size_t len = strlen(str) + 1;
	char *res = (char *)xmalloc(len);
	memcpy(res, str, len);
	return res;
}

int str_icmp(const char *a, const char *b)
{
	int ca, cb;
	for (;;)
	{
		ca = tolower((unsigned char)*a++);
		cb = tolower((unsigned char)*b++);
		if (ca != cb || !ca)
			return ca - cb;
	}
}

void str_lower(char *str)
{
	for (; *str; str++)
		*str = (char)tolower((unsigned char)*str);
}

void str_upper(char *str)
{
	for (; *str; str++)
		*str = (char)toupper((unsigned char)*str);
}

void ptrvec_init(ptrvec *vec)
{
	vec->items = NULL;
	vec->count = 0;
	vec->cap = 0;
}

void ptrvec_free(ptrvec *vec)
{
	if (vec->items)
		free(vec->items);
	ptrvec_init(vec);
}

void ptrvec_clear(ptrvec *vec)
{
	vec->count = 0;
}

void ptrvec_push(ptrvec *vec, void *item)
{
	ptrvec_insert(vec, vec->count, item);
}

void ptrvec_insert(ptrvec *vec, int index, void *item)
{
	int i;
	if (vec->count == vec->cap)
	{
		vec->cap = vec->cap ? vec->cap * 2 : 8;
		vec->items = (void **)xrealloc(vec->items, vec->cap * sizeof(void *));
	}
	for (i = vec->count; i > index; i--)
		vec->items[i] = vec->items[i - 1];
	vec->items[index] = item;
	vec->count++;
}

void ptrvec_erase(ptrvec *vec, int index)
{
	int i;
	for (i = index; i < vec->count - 1; i++)
		vec->items[i] = vec->items[i + 1];
	vec->count--;
}

int ptrvec_find(const ptrvec *vec, const void *item)
{
	int i;
	for (i = 0; i < vec->count; i++)
		if (vec->items[i] == item)
			return i;
	return -1;
}

int ptrvec_remove(ptrvec *vec, const void *item)
{
	int index = ptrvec_find(vec, item);
	if (index >= 0)
		ptrvec_erase(vec, index);
	return index >= 0;
}

void sort_ptrs(void **items, int count, int (*less)(const void *a, const void *b))
{
	int i, j;
	void *item;
	for (i = 1; i < count; i++)
	{
		item = items[i];
		for (j = i; j > 0 && less(item, items[j - 1]); j--)
			items[j] = items[j - 1];
		items[j] = item;
	}
}

/* As std::min and std::max: on a tie, the first argument. */
int min_i(int a, int b) { return b < a ? b : a; }
int max_i(int a, int b) { return a < b ? b : a; }
int clamp_i(int n, int lower, int upper) { return max_i(lower, min_i(n, upper)); }
float min_f(float a, float b) { return b < a ? b : a; }
float max_f(float a, float b) { return a < b ? b : a; }
float clamp_f(float n, float lower, float upper) { return max_f(lower, min_f(n, upper)); }
double min_d(double a, double b) { return b < a ? b : a; }
double max_d(double a, double b) { return a < b ? b : a; }
int sign_f(float val) { return (0.0f < val) - (val < 0.0f); }
int sign_i(int val) { return (0 < val) - (val < 0); }

static unsigned long rand_state = 1;

void rand_seed(unsigned long seed)
{
	rand_state = seed;
}

/* x = 16807 * x mod (2^31 - 1), in 31 bits (Schrage). */
long rand_int(void)
{
	long hi, lo, x;

	if (rand_state == 0)
		rand_state = 123459876L;
	hi = (long)(rand_state / 127773L);
	lo = (long)(rand_state % 127773L);
	x = 16807L * lo - 2836L * hi;
	if (x < 0)
		x += 0x7fffffffL;
	rand_state = (unsigned long)x;
	return x;
}

float rand_float(void)
{
	return (float)(rand_int() / (double)RAND_INT_MAX);
}

u16 rd_u16le(const u8 *ptr)
{
	return (u16)(ptr[0] | ptr[1] << 8);
}

i16 rd_i16le(const u8 *ptr)
{
	u16 val = rd_u16le(ptr);
	return (i16)(val >= 0x8000u ? (int)val - 0x10000 : (int)val);
}

u32 rd_u32le(const u8 *ptr)
{
	return (u32)ptr[0] | (u32)ptr[1] << 8 | (u32)ptr[2] << 16 | (u32)ptr[3] << 24;
}

i32 rd_i32le(const u8 *ptr)
{
	u32 val = rd_u32le(ptr);
	if (val >= 0x80000000u)
		return -(i32)(~val) - 1;
	return (i32)val;
}

/* Builds the value from the bits, so it works with any float format: IEEE,
   or the F_floating of the VAX. Values too big for the host are clamped. */
float rd_f32le(const u8 *ptr)
{
	u32 bits = rd_u32le(ptr);
	int exp = (int)(bits >> 23 & 0xFF);
	u32 mant = bits & 0x7FFFFFu;
	double val;

	if (exp == 0)
		val = ldexp((double)mant, -149);
	else if (exp >= 254)
		val = FLT_MAX;
	else
		val = ldexp((double)(mant | 0x800000u), exp - 150);
	return (float)(bits & 0x80000000u ? -val : val);
}
