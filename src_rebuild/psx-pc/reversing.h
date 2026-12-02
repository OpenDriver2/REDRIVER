#ifndef DR_REVERSING_H
#define DR_REVERSING_H

/* Reverse-engineering macros.
   [A] Adapted from REDRIVER2's Game/reversing.h. The only D1 change is
   UNIMPLEMENTED(), which routes through our StubLog so the generated linker
   stubs keep logging the first call of an untranslated function. */

/* reverse engineering stuff
   ---------------------------------------- */

/* makes short out of two bytes */
#define M_SHRT_2(a,b)	(((u_short)(a) << 8) | (u_short)(b))

/* makes int out of two shorts */
#define M_INT_2(a,b)	(((u_int)(a) << 16) | (u_int)(b))

/* makes int out of four bytes */
#define M_INT_4(a,b,c,d) (((u_int)(a) << 24) | ((u_int)(b) << 16) | ((u_int)(c) << 8) | (u_int)(d))
#define M_INT_4R(a,b,c,d) M_INT_4(d, c, b, a)

#define M_BIT(x) (1 << (x))

/* low and high byte of a short, as the IDA decompiler shows them */
#ifndef LOBYTE
#define LOBYTE(x)	((unsigned char)((x) & 0xFF))
#endif
#ifndef HIBYTE
#define HIBYTE(x)	((unsigned char)(((unsigned short)(x)) >> 8))
#endif

/* --------------------------------------- */

/* NOTE: [A] Driver 1's .c files are compiled as C (the .cpp host glue is C++),
   so the template-based asserts must be C++-only; C gets the empty macros. */
#if !defined( __TYPEINFOGEN__ ) && !defined( _lint ) && defined(_WIN32) && defined(__cplusplus)

template<bool> struct compile_time_assert_failed;
template<> struct compile_time_assert_failed<true> {};
template<int x> struct compile_time_assert_test {};
#define compile_time_assert_join2( a, b )	a##b
#define compile_time_assert_join( a, b )	compile_time_assert_join2(a,b)
#define compile_time_assert( x )			typedef compile_time_assert_test<sizeof(compile_time_assert_failed<(bool)(x)>)> compile_time_assert_join(compile_time_assert_typedef_, __LINE__)

#define assert_sizeof( type, size )						compile_time_assert( sizeof( type ) == size )
#define assert_sizeof_8_byte_multiple( type )			compile_time_assert( ( sizeof( type ) &  7 ) == 0 )
#define assert_sizeof_16_byte_multiple( type )			compile_time_assert( ( sizeof( type ) & 15 ) == 0 )
#define assert_offsetof( type, field, offset )			compile_time_assert( offsetof( type, field ) == offset )
#define assert_offsetof_8_byte_multiple( type, field )	compile_time_assert( ( offsetof( type, field ) & 7 ) == 0 )
#define assert_offsetof_16_byte_multiple( type, field )	compile_time_assert( ( offsetof( type, field ) & 15 ) == 0 )

#else

#define compile_time_assert( x )
#define assert_sizeof( type, size )
#define assert_sizeof_8_byte_multiple( type )
#define assert_sizeof_16_byte_multiple( type )
#define assert_offsetof( type, field, offset )
#define assert_offsetof_8_byte_multiple( type, field )
#define assert_offsetof_16_byte_multiple( type, field )

#endif

#ifdef _MSC_VER

#define forceinline __forceinline
#define _ALIGNED(x) __declspec(align(x))

#define ALIGNED_TYPE(s, a) typedef s _ALIGNED(a)

#else

#define forceinline inline
#define _ALIGNED(x) __attribute__ ((aligned(x)))

#define ALIGNED_TYPE(s, a) typedef struct s _ALIGNED(a)

#endif

#ifndef FUNCNAME

#ifdef _MSC_VER
#define FUNCNAME __FUNCTION__
#else
#define FUNCNAME __func__
#endif

#endif

/* Logs the first call of a not-yet-translated function. The generated stubs.c
   includes this header through stubs.h. */
#ifdef __cplusplus
extern "C" {
#endif
void StubLog(const char *name);
#ifdef __cplusplus
}
#endif

#ifndef UNIMPLEMENTED
#define UNIMPLEMENTED() { static int dr_unimpl_done = 0; \
	if (!dr_unimpl_done) { dr_unimpl_done = 1; StubLog(__FUNCTION__); } }
#endif

/* ---------------------------------------- */

#endif // DR_REVERSING_H
