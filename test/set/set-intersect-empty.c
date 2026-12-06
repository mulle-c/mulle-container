#include <stdio.h>
#include <mulle-container/mulle-container.h>

int main( void)
{
   struct mulle_set                        *dst;
   struct mulle_set                        *set1;
   struct mulle_set                        *empty;
   struct mulle_container_keycallback      callback;

   callback = mulle_container_keycallback_copied_cstring;

   dst   = mulle_set_create( 0, &callback, NULL);
   set1  = mulle_set_create( 0, &callback, NULL);
   empty = mulle_set_create( 0, &callback, NULL);

   mulle_set_set( set1, "VfL");

   // intersect a non-empty set with an empty set -> empty
   mulle_set_intersect( dst, set1, empty);
   printf( "empty-intersect count: %zu\n", mulle_set_get_count( dst));
   printf( "empty-intersect has storage: %d\n", mulle_set_get_size( dst) != 0);

   // empty set as the left operand
   mulle_set_intersect( dst, empty, set1);
   printf( "empty-left-intersect count: %zu\n", mulle_set_get_count( dst));
   printf( "empty-left-intersect has storage: %d\n", mulle_set_get_size( dst) != 0);

   // self intersection keeps the element
   mulle_set_intersect( dst, set1, set1);
   printf( "self-intersect count: %zu\n", mulle_set_get_count( dst));
   printf( "self-intersect has storage: %d\n", mulle_set_get_size( dst) != 0);
   printf( "self-intersect member: %d\n", mulle_set_member( dst, "VfL"));

   // intersection with a NULL operand is empty
   mulle_set_intersect( dst, set1, NULL);
   printf( "null-intersect count: %zu\n", mulle_set_get_count( dst));
   printf( "null-intersect has storage: %d\n", mulle_set_get_size( dst) != 0);

   mulle_set_intersect( dst, NULL, set1);
   printf( "null-left-intersect count: %zu\n", mulle_set_get_count( dst));
   printf( "null-left-intersect has storage: %d\n", mulle_set_get_size( dst) != 0);

   mulle_set_destroy( dst);
   mulle_set_destroy( set1);
   mulle_set_destroy( empty);
   return( 0);
}
