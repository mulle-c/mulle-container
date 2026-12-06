#include <stdio.h>
#include <mulle-container/mulle-container.h>

int main( void)
{
   struct mulle_set                        *dst;
   struct mulle_set                        *set1;
   struct mulle_set                        *set2;
   struct mulle_container_keycallback      callback;

   callback = mulle_container_keycallback_copied_cstring;

   dst  = mulle_set_create( 0, &callback, NULL);
   set1 = mulle_set_create( 0, &callback, NULL);
   set2 = mulle_set_create( 0, &callback, NULL);

   // union of an empty set with NULL rounds to a size of one without the
   // MULLE__POINTERSET_MIN_SIZE clamp, aborting in debug, corrupting in release
   mulle_set_union( dst, set1, NULL);
   printf( "empty-union count: %zu\n", mulle_set_get_count( dst));
   printf( "empty-union has storage: %d\n", mulle_set_get_size( dst) != 0);

   // union yielding exactly one element
   mulle_set_set( set1, "VfL");
   mulle_set_union( dst, set1, NULL);
   printf( "single-union count: %zu\n", mulle_set_get_count( dst));
   printf( "single-union has storage: %d\n", mulle_set_get_size( dst) != 0);
   printf( "single-union member: %d\n", mulle_set_member( dst, "VfL"));

   // union with NULL on the left side as well
   mulle_set_union( dst, NULL, set1);
   printf( "single-union-left-null count: %zu\n", mulle_set_get_count( dst));
   printf( "single-union-left-null has storage: %d\n", mulle_set_get_size( dst) != 0);
   printf( "single-union-left-null member: %d\n", mulle_set_member( dst, "VfL"));

   // union of two sets sharing one element -> one element
   mulle_set_set( set2, "VfL");
   mulle_set_union( dst, set1, set2);
   printf( "shared-union count: %zu\n", mulle_set_get_count( dst));

   // union of two sets that share one and differ in another -> two elements
   mulle_set_set( set2, "Bochum");
   mulle_set_union( dst, set1, set2);
   printf( "disjoint-union count: %zu\n", mulle_set_get_count( dst));
   printf( "disjoint-union has Bochum: %d\n", mulle_set_member( dst, "Bochum"));

   mulle_set_destroy( dst);
   mulle_set_destroy( set1);
   mulle_set_destroy( set2);
   return( 0);
}
