//
//  mulle--pointerset-generic.c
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
#include "mulle--pointerset-generic.h"

#include "mulle-container-math.h"
#include "mulle-container-callback.h"
#include "mulle-container-callback-global.h"

#include <stddef.h>
#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>


# pragma mark - generic operations

// suitable for use by mulle--set and mulle--pointerset

void   _mulle__pointerset_init_storage_generic( void **buf,
                                                size_t n,
                                                void *notakey)
{
   void   **p;
   void   **sentinel;

   assert( n >= 2);
   assert( mulle_is_pow2( n));

   p        = &buf[ 0];
   sentinel = &buf[ n];
   while( p < sentinel)
      *p++ = notakey;
}


void   **_mulle__pointerset_allocate_storage_generic( size_t n,
                                                      void *notakey,
                                                      struct mulle_allocator *allocator)
{
   void   **buf;

   assert( n >= 2);
   assert( mulle_is_pow2( n));

   if( notakey == NULL)
      return( mulle_allocator_calloc( allocator, n, sizeof( void *)));

   buf = mulle_allocator_malloc( allocator,
                                  mulle_allocator_size_multiply( allocator, n, sizeof( void *)));
   _mulle__pointerset_init_storage_generic( buf, n, notakey);

   return( buf);
}


void   _mulle__pointerset_release_all_generic( struct mulle__pointerset *set,
                                               const struct mulle_container_keycallback *callback,
                                               struct mulle_allocator *allocator)
{
   struct mulle__genericpointersetenumerator   rover;
   void                                        *item;

   if( callback && _mulle_container_keycallback_releases( callback))
   {
      rover = _mulle__pointerset_enumerate_generic( set, callback);
      while( _mulle__genericpointersetenumerator_next( &rover, &item))
         (*callback->release)( callback, item, allocator);
      _mulle__genericpointersetenumerator_done( &rover);
   }
}


// don't inline this (!)
void   _mulle__pointerset_reset_generic( struct mulle__pointerset *set,
                                         void *notakey)
{
   void   **p;
   void   **sentinel;

   p        = set->_storage;
   sentinel = &p[ set->_size];
   while( p < sentinel)
      *p++ = notakey;

   set->_count = 0;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   set->_n_mutations++;
#endif
}


static inline void   store_pointer_generic( void **data,
                                            size_t size,
                                            size_t i,
                                            void *p,
                                            void *notakey)
{
   while( data[ i] != notakey)
   {
      if( ++i < size)
         continue;
      i = 0;
   }

   data[ i] = p;
}


//
// `dst` is raw storage, not a set, so the mutation check must be run against
// the real `set`. Passing the storage cast to a set pointer would make
// _mulle__pointerset_keycallback_hash() read set->_n_mutations out of the
// first storage slot (strict-aliasing violation and wrong value).
//
static void   copy_storage_generic( struct mulle__pointerset *set,
                                    void **dst,
                                    size_t dst_size,
                                    void **src,
                                    size_t src_size,
                                    const struct mulle_container_keycallback *callback)
{
   void        *p;
   void        **sentinel;
   size_t      i;
   uintptr_t   hash;

   sentinel = &src[ src_size];
   while( src < sentinel)
   {
      p = *src++;
      if( p == callback->notakey)
         continue;

      hash = _mulle__pointerset_keycallback_hash( set,
                                                  callback,
                                                  p);
      i    = (size_t) mulle__pointerset_hash_for_size( hash, dst_size);
      store_pointer_generic( dst, dst_size, i, p, callback->notakey);
   }
}


static void   grow_generic( struct mulle__pointerset *set,
                            const struct mulle_container_keycallback *callback,
                            struct mulle_allocator *allocator)
{
   size_t   new_size;
   void     **buf;

   // for good "not found" performance, there should be a high possibility of
   // a NULL after each slot
   //
   new_size = set->_size * 2;
   if( new_size < set->_size)
      mulle_allocation_fail( allocator, NULL, (size_t) -1);  // overflow

   if( new_size == 0)
      new_size = MULLE__POINTERSET_INITIAL_SIZE;

   assert( MULLE__POINTERSET_INITIAL_SIZE >= 2);

   buf = _mulle__pointerset_allocate_storage_generic( new_size, callback->notakey, allocator);
   copy_storage_generic( set, buf, new_size, set->_storage, set->_size, callback);
   if( set->_storage != set->_initial_storage)
      mulle_allocator_free( allocator, set->_storage);

   set->_storage = buf;
   set->_size    = new_size;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   set->_n_mutations++;
#endif
}


static uintptr_t  _find_index_generic( void  **storage,
                                       size_t size,
                                       const void *p,
                                       void *q,
                                       size_t i,
                                       size_t *hole_index,
                                       const struct mulle_container_keycallback *callback)
{
   mulle_container_keycallback_is_equal_t   *f;
   const void                               *param1;
   const void                               *param2;
   void                                     *notakey;
   size_t                                   mask;

   f       = callback->is_equal;
   param1  = callback;
   param2  = p;
   notakey = callback->notakey;
   mask    = size - 1;

   do
   {
      if( (*f)( param1, param2, q))
         return( i);

      i = (i + 1) & mask;
      q = storage[ i];
   }
   while( q != notakey);

   *hole_index = i;
   return( mulle_not_found_e);
}


static inline uintptr_t   find_index_generic( void **storage,
                                              size_t size,
                                              const void *p,
                                              uintptr_t hash,
                                              size_t *hole_index,
                                              const struct mulle_container_keycallback *callback)
{
   void     *q;
   size_t   i;

   assert( storage);

   i = mulle__pointerset_hash_for_size( hash, size);
   q = storage[ i];
   if( q == callback->notakey)
   {
      *hole_index = i;
      return( mulle_not_found_e);
   }
   return( _find_index_generic( storage, size, p, q, i, hole_index, callback));
}


//
// returns previous value, if something is overwritten or
// notakey if its a fresh insert
//
void   *_mulle__pointerset_write_generic( struct mulle__pointerset *set,
                                          void *p,
                                          enum mulle_container_write_mode mode,
                                          const struct mulle_container_keycallback *callback,
                                          struct mulle_allocator *allocator)
{
   size_t      i;
   uintptr_t   hash;
#ifndef MULLE__CONTAINER_MUTATION_NDEBUG
   uintptr_t   memo_set = set->_n_mutations;
#endif

   hash = _mulle__pointerset_keycallback_hash( set, callback, p);
   if( set->_count)
   {
      void           *q;
      uintptr_t      found;
      size_t         hole_index;

      hole_index = 0xfeedface; // for the analyzer
      found = find_index_generic( set->_storage, set->_size, p, hash, &hole_index, callback);
#ifndef MULLE__CONTAINER_MUTATION_NDEBUG
      assert( memo_set == set->_n_mutations && "map was changed during is_equal callback");
#endif

      if( found != mulle_not_found_e)
      {
         i = (size_t) found;
         q = set->_storage[ i];
         switch( mode)
         {
         case mulle_container_overwrite_e  :
            q = set->_storage[ i];
            if( p == q)
               return( callback->notakey);

            p = _mulle__pointerset_keycallback_retain( set, callback, p, allocator);
            set->_storage[ i] = p;
            _mulle__pointerset_keycallback_release( set, callback, q, allocator);
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
            set->_n_mutations++;
#endif
            return( q);

         case mulle_container_insert_e :
            return( q);
            
         default : ;
         }
      }

      i = hole_index;
      if( ! _mulle__pointerset_is_full( set))
      {
         p = _mulle__pointerset_keycallback_retain( set, callback, p, allocator);
         set->_storage[ i] = p;
         set->_count++;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
         set->_n_mutations++;
#endif
         return( callback->notakey);
      }
   }

   if( _mulle__pointerset_is_full( set))
      grow_generic( set, callback, allocator);

   i = mulle__pointerset_hash_for_size( hash, set->_size);
   p = _mulle__pointerset_keycallback_retain( set, callback, p, allocator);
   store_pointer_generic( set->_storage, set->_size, i, p, callback->notakey);
   set->_count++;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   set->_n_mutations++;
#endif

   return( callback->notakey);
}


static void   *
   _mulle__pointerset_pointerequalitysearch_generic( struct mulle__pointerset *set,
                                                     const void *key,
                                                     void *notakey)
{
   void   **q;
   void   **sentinel;

   q        = set->_storage;
   sentinel = &q[ set->_size];

   //
   // first we search just for pointer equality of the key,
   // which can't be notakey so we don't care about notakey here
   //
   for( ; q < sentinel; q++)
      if( key == *q)
         return( (void *) key);  // pointer equality: can use key

   return( notakey);
}

// MEMO: could be global
static void   *_mulle__pointerset__get_generic( struct mulle__pointerset *set,
                                                const void *key,
                                                const struct mulle_container_keycallback *callback)
{
   uintptr_t   hash;
   size_t      i;
   size_t      mask;
   size_t      size;
   void        **storage;
   void        *found;
   void        *notakey;

   hash    = _mulle__pointerset_keycallback_hash( set, callback, key);
   storage = set->_storage;
   size    = set->_size;
   i       = mulle__pointerset_hash_for_size( hash, size);
   notakey = callback->notakey;
   mask    = size - 1;

   for(;;)
   {
      found = storage[ i];
      if( found == notakey)
         break;
      if( key == found)
         break;
      if( _mulle__pointerset_keycallback_equal( set, callback, found, key))
         break;
      i = (i + 1) & mask;
   }

   return( found);
}


void   *_mulle__pointerset_get_generic( struct mulle__pointerset *set,
                                        const void *key,
                                        const struct mulle_container_keycallback *callback)
{
   void   *value;

   // important to not hit a NULL _storage later
   if( set->_count == 0)
      return( callback->notakey);

   assert( set);
   if( set->_size <= 32)  // if the dictionary is small try to easy match
   {
      value = _mulle__pointerset_pointerequalitysearch_generic( set, key, callback->notakey);
      if( value != callback->notakey)
         return( value);
   }

   value = _mulle__pointerset__get_generic( set, key, callback);
   return( value);
}


void   _mulle__pointerset_shrink_generic( struct mulle__pointerset *set,
                                          const struct mulle_container_keycallback *callback,
                                          struct mulle_allocator *allocator)
{
   void     **buf;
   size_t   new_size;

   assert( _mulle__pointerset_is_sparse( set));

   new_size = set->_size / 2;
   while( _mulle__pointerset_is_sparse_size( set, new_size))
   {
      new_size = new_size / 2;
      if( new_size < MULLE__POINTERSET_INITIAL_SIZE)
         break;
   }

   if( new_size < MULLE__POINTERSET_INITIAL_SIZE)
      new_size = MULLE__POINTERSET_INITIAL_SIZE;
   if( new_size >= set->_size)
      return;

   assert( set->_count < new_size);

   buf = _mulle__pointerset_allocate_storage_generic( new_size, callback->notakey, allocator);
   copy_storage_generic( set, buf, new_size, set->_storage, set->_size, callback);
   if( set->_storage != set->_initial_storage)
      mulle_allocator_free( allocator, set->_storage);

   set->_storage = buf;
   set->_size    = new_size;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   set->_n_mutations++;
#endif
}


int   _mulle__pointerset_remove_generic( struct mulle__pointerset *set,
                                         const void *p,
                                         const struct mulle_container_keycallback *callback,
                                         struct mulle_allocator *allocator)
{
   uintptr_t   found;
   uintptr_t   hash;
   size_t      dst_index;
   size_t      hole_index;
   size_t      i;
   size_t      mask;
   size_t      search_start;
   size_t      size;
   void        *notakey;
   void        *q;
#ifndef MULLE__CONTAINER_MUTATION_NDEBUG
   uintptr_t   memo_set = set->_n_mutations;
#endif

   if( ! set->_count)
      return( 0);

   hash  = _mulle__pointerset_keycallback_hash( set, callback, p);
   found = find_index_generic( set->_storage, set->_size, p, hash, &hole_index, callback);
#ifndef MULLE__CONTAINER_MUTATION_NDEBUG
   assert( memo_set == set->_n_mutations && "map was changed during is_equal callback");
#endif
   if( found == mulle_not_found_e)
      return( 0);

   i = (size_t) found;
   q = set->_storage[ i];
   (callback->release)( callback, q, allocator);  // get rid of it
   set->_count--;

   // now we may need to do a whole lot of shifting, if
   // the following object isn't in its proper hash index.
   // Because of the way objects are inserted and deleted
   // we have to possibly move EVERYTHING until we hit the
   // hole.

   dst_index = i;
   size      = set->_size;
   notakey   = callback->notakey;
   mask      = size - 1;

   for(;;)
   {
      i = (i + 1) & mask;
      q = set->_storage[ i];
      if( q == notakey)
      {
         set->_storage[ dst_index] = notakey;
         break;
      }

      // check if its in the slot it's expected
      // otherwise it won't be found because of
      // the "hole" in the front we just made
      // but keep going because "wrong" hashes might be behind
      // be sure not to move items that won't be found
      hash         = _mulle__pointerset_keycallback_hash( set, callback, q);
      search_start = mulle__pointerset_hash_for_size( hash, size);

      // object better off where it is ?
      // CASE:
      // [
      //
      //
      //    2 0x5205a0 (2 0xda000000)  *delete*
      //    3 0x531ae0 (2 0xda000000)  comulleider
      //   ]
      // dst_index=2, search_start=2, index=3
      //
      // CASE:
      // [
      //
      //    1 0x5671b0 (1 0xcad00000)  *delete*
      //    2 0x5205a0 (2 0xda000000)
      //    3 0x531ae0 (3 0xdbfc0000)  comulleider
      //   ]
      // dst_index=1, search_start=3, index=3
      //
      // CASE:
      // [
      //
      //    1 0x5671b0 (1 0xcad00000)  *delete*
      //    2 0x5205a0 (2 0xda000000)  comulleider
      //
      //   ]
      // dst_index=1, search_start=2, index=2
      //
      // CASE:
      // [
      //    0 0x537a40 (0 0xdbfc0000)  comulleider
      //
      //
      //    3 0x531ae0 (3 0xdbfc0000)  *delete*
      //   ]
      // dst_index=3, search_start=0, index=0
      //
      // CASE:
      // [
      //    0 0x537a40 (2 0xda000000)  comulleider
      //
      //    2 0x5205a0 (2 0xda000000)
      //    3 0x531ae0 (2 0xda000000)  *delete*
      //   ]
      // dst_index=3, search_start=2, index=0
      //
      // CASE:
      // [
      //    0 0x537a40 (0 0xdbfc0000)  *delete*
      //    1 0x5205a0 (3 0xda000000)  comulleider
      //
      //    3 0x531ae0 (3 0xdbfc0000)  *delete*
      //   ]
      // dst_index=3, search_start=3, index=1
      //
      // CASE:
      // [
      //    0 0x537a40 (0 0xdbfc0000)  *delete*
      //    1 0x5205a0 (3 0xda000000)  comulleider
      //
      //    3 0x531ae0 (3 0xdbfc0000)
      //   ]
      // dst_index=0, search_start=3, index=1


      if( search_start > i)  // object from wrapped insert ?
      {                          //
         if( dst_index > i)  // would this move to a non-wrapped position ?
         {
            if( search_start > dst_index)  // would it be found there ?
               continue;                   // no ->
         }
         // wrapped objects love movin ahead ...
      }
      else
      {
         if( dst_index > i)           // hmm search wrapped, object is as happy as a pig in a sty
            continue;
         if( search_start > dst_index)    // would it be found there ?
            continue;                     // no ->
      }
      // move it up
      set->_storage[ dst_index] = q;
      dst_index                 = i;
   }
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   set->_n_mutations++;
#endif
   return( 1);
}


void  _mulle__pointerset_copy_items_generic( struct mulle__pointerset *dst,
                                             struct mulle__pointerset *src,
                                             const struct mulle_container_keycallback *callback,
                                             struct mulle_allocator *allocator)
{
   struct mulle__genericpointersetenumerator  rover;
   void                                       *item;

   rover = _mulle__pointerset_enumerate_generic( src, callback);
   while( _mulle__genericpointersetenumerator_next( &rover, &item))
   {
      _mulle__pointerset_set_generic( dst, item, callback, allocator);
   }
   mulle__genericpointersetenumerator_done( &rover);
}


void   _mulle__pointerset_intersect_generic( struct mulle__pointerset *dst,
                                             struct mulle__pointerset *a,
                                             struct mulle__pointerset *b,
                                             const struct mulle_container_keycallback *callback,
                                             struct mulle_allocator *allocator)
{
   struct mulle__genericpointersetenumerator  rover;
   struct mulle__pointerset                   tmp = { 0};
   void                                       *item;
   void                                       *found;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   uintptr_t                                  memo;
#endif

   // Create temporary set, if any of a or b is NULL or empty, we can skip
   // this as the intersection is empty
   if( a && b && a->_count && b->_count)
   {
      tmp._size    = a->_size;
      if( tmp._size < MULLE__POINTERSET_MIN_SIZE)
         tmp._size = MULLE__POINTERSET_MIN_SIZE;
      tmp._storage = _mulle__pointerset_allocate_storage_generic( tmp._size,
                                                                  callback->notakey,
                                                                  allocator);

      // Build intersection in temporary set
      rover = _mulle__pointerset_enumerate_generic( a, callback);
      while( _mulle__genericpointersetenumerator_next( &rover, &item))
      {
         found = _mulle__pointerset_get_generic( b, item, callback);
         if( found != callback->notakey)
            _mulle__pointerset_set_generic( &tmp, item, callback, allocator);
      }
      mulle__genericpointersetenumerator_done( &rover);
   }

   //
   // Swap storage between dst and tmp, we do it like this so dst can also
   // be a or b
   //
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   memo = dst->_n_mutations;
#endif
   _mulle__pointerset_release_all_generic( dst, callback, allocator);
   _mulle__pointerset_done( dst, allocator);

   *dst = tmp;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   dst->_n_mutations = memo + 1;
#endif
}


void   _mulle__pointerset_union_generic( struct mulle__pointerset *dst,
                                         struct mulle__pointerset *a,
                                         struct mulle__pointerset *b,
                                         const struct mulle_container_keycallback *callback,
                                         struct mulle_allocator *allocator)
{
   size_t                     count;
   struct mulle__pointerset   tmp = { 0};
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   uintptr_t                  memo;
#endif

   // Create temporary set, if both a and b are NULL or empty, we can skip
   // this as the union is empty. Don't test the rounded size for this:
   // mulle_pow2round( 0) is 1, which would allocate a too small set.
   count = (a ? a->_count : 0) + (b ? b->_count : 0);
   if( count)
   {
      tmp._size = mulle_pow2round( count);
      if( tmp._size < MULLE__POINTERSET_MIN_SIZE)
         tmp._size = MULLE__POINTERSET_MIN_SIZE;
      tmp._storage = _mulle__pointerset_allocate_storage_generic( tmp._size,
                                                                  callback->notakey,
                                                                  allocator);
      if( a)
         _mulle__pointerset_copy_items_generic( &tmp, a, callback, allocator);
      if( b)
         _mulle__pointerset_copy_items_generic( &tmp, b, callback, allocator);
   }

   //
   // Swap storage between dst and tmp, we do it like this so dst can also
   // be a or b
   //
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   memo = dst->_n_mutations;
#endif
   _mulle__pointerset_release_all_generic( dst, callback, allocator);
   _mulle__pointerset_done( dst, allocator);

   *dst = tmp;
#if MULLE__CONTAINER_HAVE_MUTATION_COUNT
   dst->_n_mutations = memo + 1;
#endif
}
