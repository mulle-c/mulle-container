//
//  mulle--structarray.h
//  mulle-container
//
//  Copyright (c) 2020 Nat! - Mulle kybernetiK.
//  All rights reserved.
//
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
//
#ifndef mulle__structarray_h__
#define mulle__structarray_h__

#include "include.h"

#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
#include <assert.h>


//
// This is a growing array of struct sized structs.
// It has been coded for a fast "reserve" operation.
// the "internal" sizeof struct needs to be properly aligned, therefore this
// maybe larger than copy. But on "ingress" we can only copy the original
// sizeof, which could be misaligned ? Not 100% sure if this isn't just
// paranoia though, but the point of MULLE__STRUCTARRAY_ALIGNED_SIZE is to
// widen the internal size, if that is superfluous then _copy_sizeof_struct
// should be too. So: _copy_sizeof_struct <= _sizeof_struct
//
#define _MULLE__STRUCTARRAY_BASE  \
   void     *_storage;            \
   void     *_curr;               \
   void     *_sentinel;           \
   void     *_initial_storage;    \
   size_t   _sizeof_struct;       \
   size_t   _copy_sizeof_struct


#ifndef MULLE__CONTAINER_MISER_MODE

#define MULLE__STRUCTARRAY_BASE   \
    _MULLE__STRUCTARRAY_BASE;     \
    uintptr_t  _n_mutations

#else

#define MULLE__STRUCTARRAY_BASE   \
    _MULLE__STRUCTARRAY_BASE

#endif

// Sentinel: none. Index-based access, memcpy value semantics.
//
struct mulle__structarray
{
   MULLE__STRUCTARRAY_BASE;
};


#define MULLE__STRUCTARRAY_ALIGNED_SIZE( type)  \
   (size_t) ((sizeof( type) + alignof( type) - 1) / alignof( type) * alignof( type))


#define MULLE__STRUCTARRAY_DATA( storage, type, count)                        \
   ((struct mulle__structarray)                                               \
   {                                                                          \
      ._storage                 = (storage),                                  \
      ._curr                    = (storage),                                  \
      ._sentinel                = &((char *) (storage))[ (count) * MULLE__STRUCTARRAY_ALIGNED_SIZE( type)], \
      ._initial_storage         = (storage),                                  \
      ._sizeof_struct           = MULLE__STRUCTARRAY_ALIGNED_SIZE( type),     \
      ._copy_sizeof_struct      = sizeof( type)                               \
   })


static inline struct mulle__structarray  *
   mulle__structarray_alloc( struct mulle_allocator *allocator)
{
   struct mulle__structarray   *array;

   array = mulle_allocator_malloc( allocator, sizeof( struct mulle__structarray));
   return( array);
}


MULLE_C_NONNULL_FIRST
static inline void   _mulle__structarray_init( struct mulle__structarray *array,
                                               size_t sizeof_struct,
                                               size_t alignof_struct,
                                               size_t capacity,
                                               struct mulle_allocator *allocator)
{
   MULLE__CONTAINER_GLOBAL
   void   _mulle__structarray_sizeto( struct mulle__structarray *array,
                                      size_t new_size,
                                      struct mulle_allocator *allocator);

   memset( array, 0, sizeof( *array));

   array->_sizeof_struct      = (size_t) ((sizeof_struct + alignof_struct - 1) / alignof_struct * alignof_struct);
   array->_copy_sizeof_struct = sizeof_struct;
   assert( array->_sizeof_struct);

   if( capacity)
      _mulle__structarray_sizeto( array, capacity, allocator);

#ifndef MULLE__CONTAINER_MISER_MODE
   // see mulle--pointerqueue.h: the counter is always part of the struct
   array->_n_mutations = 0;
#endif
}


MULLE_C_NONNULL_FIRST
static inline void
   _mulle__structarray_init_with_static_storage( struct mulle__structarray *array,
                                                 size_t sizeof_struct,
                                                 size_t alignof_struct,
                                                 size_t count,
                                                 void  *storage)
{
   memset( array, 0, sizeof( *array));

   array->_storage            = storage;
   array->_curr               = storage;
   array->_sizeof_struct      = (size_t) ((sizeof_struct + alignof_struct - 1) / alignof_struct * alignof_struct);
   array->_sentinel           = &((char *) array->_storage)[ count * array->_sizeof_struct];
   array->_initial_storage    = storage;
   array->_copy_sizeof_struct = sizeof_struct;
#ifndef MULLE__CONTAINER_MISER_MODE
   // see mulle--pointerqueue.h: the counter is always part of the struct
   array->_n_mutations        = 0;
#endif

   assert( array->_sizeof_struct);
}



static inline struct mulle__structarray *
   mulle__structarray_create( size_t sizeof_struct,
                              size_t alignof_struct,
                              size_t capacity,
                              struct mulle_allocator *allocator)
{
   struct mulle__structarray  *array;

   array = mulle__structarray_alloc( allocator);
   _mulle__structarray_init( array, sizeof_struct, alignof_struct, capacity, allocator);
   return( array);
}


MULLE_C_NONNULL_FIRST
static inline void   _mulle__structarray_done( struct mulle__structarray *array,
                                               struct mulle_allocator *allocator)
{
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif

   if( ! array->_initial_storage)
      mulle_allocator_free( allocator, array->_storage);
#ifdef DEBUG
   mulle_memset_uint32( array, 0xDEADDEAD,sizeof( struct mulle__structarray));
#endif
}



static inline void   mulle__structarray_destroy( struct mulle__structarray *array,
                                                 struct mulle_allocator *allocator)
{
   if( array)
   {
      _mulle__structarray_done( array, allocator);
      mulle_allocator_free( allocator, array);
   }
}


MULLE_C_NONNULL_FIRST
static inline void   _mulle__structarray_reset( struct mulle__structarray *array)
{
   array->_curr = array->_storage;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
}


# pragma mark - petty accessors


// MULLE_C_NONNULL_FIRST
// static inline void *
//    _mulle__structarray_get_storage( struct mulle__structarray *array)
// {
//    return( array->_storage);
// }
//

// if you crash here, you forgot to initialize the array
MULLE_C_NONNULL_FIRST
static inline size_t
   _mulle__structarray_get_count( struct mulle__structarray *array)
{
   size_t   length;

   // we don't crash anymore on a zero array
   length = (size_t) ((char *) array->_curr - (char *) array->_storage);
   return( length ? length / array->_sizeof_struct : length);
}


static inline size_t
   mulle__structarray_get_count( struct mulle__structarray *array)
{
   if( ! array)
      return( 0);
   return( _mulle__structarray_get_count( array));
}


static inline size_t
   _mulle__structarray_get_used( struct mulle__structarray *array)
{
   return (_mulle__structarray_get_count( array));
}


// cheaper as we don't divide here
MULLE_C_NONNULL_FIRST
static inline size_t
   _mulle__structarray_get_used_as_length( struct mulle__structarray *array)
{
   return( (size_t) ((char *) array->_curr - (char *) array->_storage));
}


//
// Returns a pointer suitable for NSFastEnumeration's mutationsPtr. The value
// it points to changes whenever the array is mutated.
//
// If mutation counting is disabled, fall back to the write pointer, which is
// present in every configuration. It changes whenever the count changes, but
// not on in-place replacement, so a remove+add within an enumeration can slip
// through undetected.
//
MULLE_C_NONNULL_FIRST
static inline uintptr_t *
   _mulle__structarray_get_mutation_pointer( struct mulle__structarray *array)
{
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   return( &array->_n_mutations);
#else
   return( (uintptr_t *) &array->_curr);
#endif
}


static inline uintptr_t *
   mulle__structarray_get_mutation_pointer( struct mulle__structarray *array)
{
   return( array ? _mulle__structarray_get_mutation_pointer( array) : NULL);
}


MULLE_C_NONNULL_FIRST
static inline size_t
   _mulle__structarray_get_element_size( struct mulle__structarray *array)
{
   return( (size_t) array->_sizeof_struct);
}


MULLE_C_NONNULL_FIRST
static inline size_t
   _mulle__structarray_get_size( struct mulle__structarray *array)
{
   size_t   length;

   length = (size_t) ((char *) array->_sentinel - (char *) array->_storage);
   return( length ? length / array->_sizeof_struct : 0);
}


MULLE_C_NONNULL_FIRST
static inline size_t
   _mulle__structarray_get_size_as_length( struct mulle__structarray *array)
{
   return( (size_t) ((char *) array->_sentinel - (char *) array->_storage));
}



MULLE_C_NONNULL_FIRST
static inline void *
   _mulle__structarray_get_first( struct mulle__structarray *array)
{
   return( array->_curr > array->_storage ? array->_storage : NULL);
}


// use in conjunction with guarantee only
MULLE_C_NONNULL_FIRST
static inline void *
   _mulle__structarray_get_current( struct mulle__structarray *array)
{
   return( array->_curr);
}


MULLE_C_NONNULL_FIRST
static inline void *
   _mulle__structarray_get_lenient( struct mulle__structarray *array, size_t i)
{
   char   *address;

   address = &((char *) array->_storage)[ array->_sizeof_struct * i];
   if( address >= (char *) array->_sentinel)
      return( NULL);

   assert( address >= (char *) array->_storage);
   return( address);
}


//
// Returns a pointer into the contiguous storage at index `i`.
// The returned pointer is valid until the next realloc-triggering operation
// (add beyond capacity, grow, guarantee beyond remaining space).
//
MULLE_C_NONNULL_FIRST
static inline void *
   _mulle__structarray_get( struct mulle__structarray *array, size_t i)
{
   char   *address;

   assert( array);

   address = &((char *) array->_storage)[ array->_sizeof_struct * i];

   assert( address >= (char *) array->_storage);
   assert( address < (char *) array->_sentinel);

   return( address);
}


MULLE_C_NONNULL_FIRST
static inline void *
   _mulle__structarray_get_last( struct mulle__structarray *array)
{
   if( array->_curr == array->_storage)
      return( NULL);

   assert( (char *) array->_curr - array->_sizeof_struct >= (char *) array->_storage);
   return(  (char *) array->_curr - array->_sizeof_struct);
}


static inline void *
   mulle__structarray_get_last( struct mulle__structarray *array)
{
   if( ! array)
      return( NULL);
   return( _mulle__structarray_get_last( array));
}



MULLE__CONTAINER_GLOBAL
void   _mulle__structarray_insert_in_range( struct mulle__structarray *array,
                                            struct mulle_range range,
                                            void *items,
                                            struct mulle_allocator *allocator);

static inline
void   mulle__structarray_insert_in_range( struct mulle__structarray *array,
                                           struct mulle_range range,
                                           void **items,
                                           struct mulle_allocator *allocator)
{
   if( array)
      _mulle__structarray_insert_in_range( array, range, items, allocator);
}



MULLE_C_NONNULL_FIRST_THIRD
static inline void
   _mulle__structarray_insert( struct mulle__structarray *array,
                               uintptr_t location,
                               void *item,
                               struct mulle_allocator *allocator)
{
   _mulle__structarray_insert_in_range( array, mulle_range_make( location, 1), item, allocator);
}


MULLE_C_NONNULL_THIRD
static inline void
   mulle__structarray_insert( struct mulle__structarray *array,
                               uintptr_t location,
                               void *item,
                               struct mulle_allocator *allocator)
{
   if( array)
      _mulle__structarray_insert_in_range( array, mulle_range_make( location, 1), item, allocator);
}



MULLE__CONTAINER_GLOBAL
void   _mulle__structarray_remove_in_range( struct mulle__structarray *array,
                                            struct mulle_range range);


static inline void   _mulle__structarray_remove_at_index( struct mulle__structarray *array,
                                                          uintptr_t location)
{
   _mulle__structarray_remove_in_range( array, mulle_range_make( location, 1));
}


static inline void
   _mulle__structarray_remove_last( struct mulle__structarray *array)
{
   if( array->_curr > array->_storage)
   {
      array->_curr = _mulle__structarray_get_last( array);
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
      array->_n_mutations++;
#endif
   }
}



# pragma mark - array operations

MULLE_C_NONNULL_FIRST_SECOND
static inline void *
   _mulle__structarray_add( struct mulle__structarray *array,
                            void *item,
                            struct mulle_allocator *allocator)
{
   void   *adr;

   MULLE__CONTAINER_GLOBAL
   void   _mulle__structarray_grow( struct mulle__structarray *array,
                                    struct mulle_allocator *allocator);

   assert( array->_sizeof_struct);

   if( array->_curr == array->_sentinel)
      _mulle__structarray_grow( array, allocator);

   adr = array->_curr;
   memcpy( array->_curr, item, array->_copy_sizeof_struct);
   array->_curr = &((char *) array->_curr)[ array->_sizeof_struct];
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
   return( adr);
}


// currently pop doesn't shrink the allocated memory, though we pass
// an allocator (for future)
static inline int
   _mulle__structarray_pop( struct mulle__structarray *array,
                            void *item,
                            struct mulle_allocator *allocator)
{
   void   *adr;

   MULLE_C_UNUSED( allocator);

   adr = _mulle__structarray_get_last( array);
   if( ! adr)
      return( 0);

   memcpy( item, adr, array->_copy_sizeof_struct);
   array->_curr = adr;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
   return( 1);
}


static inline void
   _mulle__structarray_set( struct mulle__structarray *array,
                            size_t i,
                            void *item)
{
   void  *address;

   address = _mulle__structarray_get( array, i);
   memcpy( address, item, array->_copy_sizeof_struct);
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
}




MULLE_C_NONNULL_FIRST_SECOND
static inline void
   _mulle__structarray_add_guaranteed( struct mulle__structarray *array,
                                       void *item)
{
   assert( array->_sizeof_struct);
   assert( array->_curr < array->_sentinel);

   memcpy( array->_curr, item, array->_copy_sizeof_struct);
   array->_curr = &((char *) array->_curr)[ array->_sizeof_struct];
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
}


//
// Returns a pointer to reserved storage for `count` elements.
// The returned pointer is valid until the next operation that may realloc:
// add, grow, or another guarantee/advance beyond remaining capacity.
// All previously obtained element pointers (from get, guarantee, advance)
// are also invalidated by a realloc.
//
MULLE__CONTAINER_GLOBAL
MULLE_C_NONNULL_FIRST
void   *_mulle__structarray_guarantee( struct mulle__structarray *array,
                                       size_t count,
                                       struct mulle_allocator *allocator);


MULLE_C_NONNULL_FIRST
static inline void *
   _mulle__structarray_advance( struct mulle__structarray *array,
                                size_t count,
                                struct mulle_allocator *allocator)
{
   void   *reserved;

   reserved = _mulle__structarray_guarantee( array, count, allocator);
   if( reserved)
      array->_curr = &((char *) array->_curr)[ array->_sizeof_struct * count];
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
   return( reserved);
}


MULLE_C_NONNULL_FIRST_SECOND
static inline void
   _mulle__structarray_assert_pointer( struct mulle__structarray *array,
                                       void *pointer)
{
   assert( (char *) pointer >= (char *) array->_storage &&
           (char *) pointer < (char *) array->_curr);
   assert( ((char *) pointer - (char *) array->_storage) % array->_sizeof_struct == 0);

   MULLE_C_UNUSED( array);
   MULLE_C_UNUSED( pointer);
}


MULLE__CONTAINER_GLOBAL
void   mulle__structarray_add_structarray( struct mulle__structarray *array,
                                           struct mulle__structarray *other,
                                           struct mulle_range range,
                                           struct mulle_allocator *allocator);

MULLE_C_NONNULL_FIRST
static inline void *
   _mulle__structarray_reserve( struct mulle__structarray *array,
                                struct mulle_allocator *allocator)
{
   void   *reserved;

   reserved = _mulle__structarray_guarantee( array, 1, allocator);
   if( reserved)
      array->_curr = &((char *) array->_curr)[ array->_sizeof_struct];
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
   return( reserved);
}


MULLE_C_NONNULL_FIRST
static inline void
   _mulle__structarray_size_to_fit( struct mulle__structarray *array,
                                    struct mulle_allocator *allocator)
{
   MULLE__CONTAINER_GLOBAL
   void   _mulle__structarray_sizeto( struct mulle__structarray *array,
                                      size_t new_size,
                                      struct mulle_allocator *allocator);

   _mulle__structarray_sizeto( array, _mulle__structarray_get_used( array), allocator);
}


MULLE__CONTAINER_GLOBAL
MULLE_C_NONNULL_FIRST
size_t   _mulle__structarray_set_count( struct mulle__structarray *array,
                                        size_t count,
                                        struct mulle_allocator *allocator);

MULLE__CONTAINER_GLOBAL
MULLE_C_NONNULL_FIRST
void   _mulle__structarray_zero_to_count( struct mulle__structarray *array,
                                          size_t count,
                                          struct mulle_allocator *allocator);


typedef int   mulle_structarray_cmp_t( void *, void *, void *);

MULLE_C_NONNULL_FIRST
static inline void
   _mulle__structarray_qsort_r_inline( struct mulle__structarray *array,
                                       mulle_structarray_cmp_t *compare,
                                       void *userinfo)
{
   _mulle_qsort_r_inline( array->_storage,
                          _mulle__structarray_get_count( array),
                          array->_sizeof_struct,
                          (mulle_qsort_r_cmp_t *) compare,
                          userinfo);
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
}


static inline void
   mulle__structarray_qsort_r_inline( struct mulle__structarray *array,
                                      mulle_structarray_cmp_t *compare,
                                      void *userinfo)
{
   if( array)
      _mulle__structarray_qsort_r_inline( array, compare, userinfo);
}


MULLE_C_NONNULL_FIRST
static inline void
   _mulle__structarray_qsort_r( struct mulle__structarray *array,
                                mulle_structarray_cmp_t *compare,
                                void *userinfo)
{
   mulle_qsort_r( array->_storage,
                  _mulle__structarray_get_count( array),
                  array->_sizeof_struct,
                  (mulle_qsort_r_cmp_t *) compare,
                  userinfo);
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   array->_n_mutations++;
#endif
}


static inline void
   mulle__structarray_qsort_r( struct mulle__structarray *array,
                               mulle_structarray_cmp_t *compare,
                               void *userinfo)
{
   if( array)
      _mulle__structarray_qsort_r( array, compare, userinfo);
}


#pragma mark - extract


// the returned data is always allocated even if storage is still static
MULLE__CONTAINER_GLOBAL
MULLE_C_NONNULL_FIRST
struct mulle_data
   _mulle__structarray_extract_data( struct mulle__structarray *array,
                                     struct mulle_allocator *allocator);


#pragma mark - structarray enumerator

#define _MULLE__STRUCTARRAYENUMERATOR_BASE   \
   void     *_curr;                          \
   void     *_sentinel;                      \
   size_t   _sizeof_struct

//
// could also use MULLE__CONTAINER_MISER_MODE, but enumerators are not to
// be stored over the length of a function call
//
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT

#define MULLE__STRUCTARRAYENUMERATOR_BASE    \
    _MULLE__STRUCTARRAYENUMERATOR_BASE;      \
    struct mulle__structarray *_array;       \
    uintptr_t  _n_mutations

#else

#define MULLE__STRUCTARRAYENUMERATOR_BASE    \
    _MULLE__STRUCTARRAYENUMERATOR_BASE

#endif


struct mulle__structarrayenumerator
{
   MULLE__STRUCTARRAYENUMERATOR_BASE;
};

#define mulle__structarrayenumerator_empty  \
   ((struct mulle__structarrayenumerator) { 0 })


MULLE_C_NONNULL_FIRST
static inline struct mulle__structarrayenumerator
   _mulle__structarray_enumerate( struct mulle__structarray *array)
{
   struct mulle__structarrayenumerator   rover;

   rover._curr          = array->_storage;
   rover._sentinel      = array->_curr;
   rover._sizeof_struct = array->_sizeof_struct;

#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   rover._n_mutations   = array->_n_mutations;
   rover._array         = array;
#endif

   assert( (char *) rover._sentinel >= (char *) rover._curr);

   return( rover);
}


static inline struct mulle__structarrayenumerator
   mulle__structarray_enumerate( struct mulle__structarray *array)
{
   if( ! array)
      return( mulle__structarrayenumerator_empty);
   return( _mulle__structarray_enumerate( array));
}


MULLE_C_NONNULL_FIRST_SECOND
static inline int
   _mulle__structarrayenumerator_next( struct mulle__structarrayenumerator *rover,
                                       void **item)
{
   if( rover->_curr < rover->_sentinel)
   {
      // assert here coz rover->_array could be NULL
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
      assert( rover->_array->_n_mutations == rover->_n_mutations && "array was modified during enumeration");
#endif
      *item        = rover->_curr;
      rover->_curr = &((char *) rover->_curr)[ rover->_sizeof_struct];
      return( 1);
   }
   *item = NULL;
   return( 0);
}


static inline int
   mulle__structarrayenumerator_next( struct mulle__structarrayenumerator *rover,
                                      void **item)
{
   if( ! rover || rover->_curr >= rover->_sentinel)
   {
      if( item)
         *item = NULL;
      return( 0);
   }

   if( item)
      *item = rover->_curr;
   rover->_curr = &((char *) rover->_curr)[ rover->_sizeof_struct];
   return( 1);
}


MULLE_C_NONNULL_FIRST
static inline void
   _mulle__structarrayenumerator_done( struct mulle__structarrayenumerator *rover)
{
   MULLE_C_UNUSED( rover);
}


static inline void
   mulle__structarrayenumerator_done( struct mulle__structarrayenumerator *rover)
{
   MULLE_C_UNUSED( rover);
}


#pragma mark - reverse enumerator

#define MULLE__STRUCTARRAYREVERSEENUMERATOR_BASE MULLE__STRUCTARRAYENUMERATOR_BASE

struct mulle__structarrayreverseenumerator
{
   MULLE__STRUCTARRAYREVERSEENUMERATOR_BASE;
};


#define mulle__structarrayreverseenumerator_empty  \
   ((struct mulle__structarrayreverseenumerator) { 0 })


static inline struct mulle__structarrayreverseenumerator
   _mulle__structarray_reverseenumerate( struct mulle__structarray *array)
{
   struct mulle__structarrayreverseenumerator   rover;

   rover._curr          = array->_curr;
   rover._sentinel      = array->_storage;
   rover._sizeof_struct = array->_sizeof_struct;

#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   rover._n_mutations   = array->_n_mutations;
   rover._array         = array;
#endif

   assert( (char *) rover._curr >= (char *) rover._sentinel);

   return( rover);
}


static inline struct mulle__structarrayreverseenumerator
   mulle__structarray_reverseenumerate( struct mulle__structarray *array)
{
   if( ! array)
      return( mulle__structarrayreverseenumerator_empty);
   return( _mulle__structarray_reverseenumerate( array));
}


MULLE_C_NONNULL_FIRST_SECOND
static inline int
   _mulle__structarrayreverseenumerator_next( struct mulle__structarrayreverseenumerator *rover,
                                              void **item)
{
   if( rover->_curr > rover->_sentinel)
   {
      // assert here coz rover->_array could be NULL
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
      assert( rover->_array->_n_mutations == rover->_n_mutations && "array was modified during enumeration");
#endif
      rover->_curr = (char *) rover->_curr - rover->_sizeof_struct;
      *item = rover->_curr;
      return( 1);
   }

   *item = NULL;
   return( 0);
}


static inline int
   mulle__structarrayreverseenumerator_next( struct mulle__structarrayreverseenumerator *rover,
                                             void **item)
{
   if( ! rover || rover->_curr <= rover->_sentinel)
   {
      if( item)
         *item = NULL;      
      return( 0);
   }

   rover->_curr = (char *) rover->_curr - rover->_sizeof_struct;
   if( item)
      *item = rover->_curr;
   return( 1);
}


MULLE_C_NONNULL_FIRST
static inline void
   _mulle__structarrayreverseenumerator_done( struct mulle__structarrayreverseenumerator *rover)
{
   MULLE_C_UNUSED( rover);
}


static inline void
   mulle__structarrayreverseenumerator_done( struct mulle__structarrayreverseenumerator *rover)
{
   MULLE_C_UNUSED( rover);
}



//
// we have to keep storage out of the for loop
//
#define mulle__structarray_do( name, type)                                    \
   for( struct mulle__structarray                                             \
           name ## __array = MULLE__STRUCTARRAY_DATA( NULL, type, 0),         \
           *name = &name ## __array,                                          \
           *name ## __i = NULL;                                               \
        ! name ## __i;                                                        \
        name ## __i =                                                         \
        (                                                                     \
           _mulle__structarray_done( &name ## __array, NULL),                 \
           (void *) 0x1                                                       \
        )                                                                     \
      )                                                                       \
                                                                              \
      MULLE_C_CONFINED_LOOP                                                   \
      for( int  name ## __j = 0;    /* break protection */                    \
           name ## __j < 1;                                                   \
           name ## __j++)


#define mulle__structarray_do_flexible( name, type, stackcount)               \
   type   name ## __storage[ stackcount];                                     \
   for( struct mulle__structarray                                             \
           name ## __array =                                                  \
              MULLE__STRUCTARRAY_DATA( name ## __storage, type, stackcount),  \
           *name = &name ## __array,                                          \
           *name ## __i = NULL;                                               \
        ! name ## __i;                                                        \
        name ## __i =                                                         \
        (                                                                     \
           _mulle__structarray_done( &name ## __array, NULL),                 \
           (void *) 0x1                                                       \
        )                                                                     \
      )                                                                       \
                                                                              \
      MULLE_C_CONFINED_LOOP                                                   \
      for( int  name ## __j = 0;    /* break protection */                    \
           name ## __j < 1;                                                   \
           name ## __j++)



// created by make-container-for.sh src/array/struct/mulle--structarray.c

#define mulle__structarray_for( name, item)                                              \
   assert( sizeof( item) == sizeof( void *));                                            \
   for( struct mulle__structarrayenumerator                                              \
           rover__ ## item = mulle__structarray_enumerate( name),                        \
           *rover__  ## item ## __i = (void *) 0;                                        \
        ! rover__  ## item ## __i;                                                       \
        rover__ ## item ## __i = (_mulle__structarrayenumerator_done( &rover__ ## item), \
                                   (void *) 1))                                          \
      while( _mulle__structarrayenumerator_next( &rover__ ## item, (void **) &item))


// created by make-container-for.sh --reverse src/array/struct/mulle--structarray.c

#define mulle__structarray_for_reverse( name, item)                                             \
   assert( sizeof( item) == sizeof( void *));                                                   \
   for( struct mulle__structarrayreverseenumerator                                              \
           rover__ ## item = mulle__structarray_reverseenumerate( name),                        \
           *rover__  ## item ## __i = (void *) 0;                                               \
        ! rover__  ## item ## __i;                                                              \
        rover__ ## item ## __i = (_mulle__structarrayreverseenumerator_done( &rover__ ## item), \
                                   (void *) 1))                                                 \
      while( _mulle__structarrayreverseenumerator_next( &rover__ ## item, (void **) &item))


#endif

