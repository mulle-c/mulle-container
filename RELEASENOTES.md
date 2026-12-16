### 10.1.5






* ``mulle_set_union`/`mulle_set_intersect`` (and their ``mulle__`` counterparts) treat a `NULL` `a` or `b` operand as an empty set: it contributes nothing to a union and makes an intersection empty, while `dst` must stay non-`NULL`
* README build instructions now fetch `mulle-c11` via `FetchContent`



* ``mulle_set_intersect`` and ``mulle_set_union`` (and the pointerset variants) now accept a NULL left or right operand, treating it as an empty set instead of dereferencing it
* intersection with a NULL operand yields an empty result, while union with a NULL operand yields the other set
* added tests covering NULL-operand intersection and union

### 10.1.4




* plain ``add_subdirectory()`` consumers that only call ``target_link_libraries()`` can again include headers by their installed-style path (e.g. ``<mulle-container/mulle-container.h>``); the library now re-exports its interface include directory
* the library is now compiled as strict ANSI/ISO C11 with no feature-test macros, so POSIX/BSD calls fail instead of slipping through — matching the newly advertised `std: C11` and `apis: ansi` badges
* pointermap, pointerset and pointerpairarray tests now key on objects with stable addresses, so they no longer depend on string literal merging and pass under compilers like tcc









* public container structs now embed the internal struct as a member instead of
  repeating its fields through a macro, eliminating the C11 strict-aliasing
  violation that GCC could exploit at -O2/-O3 to silently corrupt state
* add ``mulle_*_get_mutation_pointer`` to every container, exposing the mutation
  counter for external fast enumeration (e.g. NSFastEnumeration's mutationsPtr)
* set, map and struct enumerators now detect and assert when the container is
  mutated during enumeration
* repair the long-broken ``_for`` / ``_for_reverse`` convenience macros, whose
  enumerator call sites had stale signatures and had never compiled
* fix a zero-length copy in ``mulle__pointerpairarray_get_in_range``

**BREAKING**: the public struct layout and the ``MULLE_*_BASE`` composition macros

### 10.1.3







* all allocations now use overflow-checked ``mulle_allocator_size_multiply`/`size_add`;` growth overflow calls ``mulle_allocation_fail`` instead of `abort`
* structarray elements are now properly aligned (correct round-up of ``sizeof_struct`)` and static-storage sentinels are computed with the right stride
* pointermap `insert`/`register` no longer misreport duplicate inserts (or drop the new value) when the existing value is NULL
* rangeset greater-than searches no longer overflow at ``mulle_range_location_max``
* rangemap handles empty maps safely: no NULL-pointer arithmetic in ``get_ranges_values`,` ``get_exact`` (sets errno), or enumeration
* pointerpair pointer/intptr key compares return normalized -1/0/1 instead of a raw (and potentially overflowing) difference
* ``mulle_array_member`` is now NULL-safe; array range removals clamp out-of-bounds ranges instead of overrunning
* pointerset enumerator mutation detection now also covers remove and shrink




* added BSD 3-clause license headers to all source files missing them
* documented MSVC C1001 optimizer crashes on memcpy() calls with /O2

### 10.1.3 (unreleased)

Fixes:

- `_mulle__rangeset_shift` no longer crashes when a shift empties the set
  (NULL-deref guard). Regression test: `test/rangeset/30_shift/shift-to-empty.c`
- `_mulle__rangeset_shrink_to_fit` now actually shrinks (inverted condition).
  Regression test: `test/rangeset/60_operations/shrink-to-fit.c`
- `mulle_pointerpair_qsort_r` dispatches to the correct comparator fast
  path (pointer vs. string key were swapped)
- `mulle_structarray_init_default` macro signature changed from
  `( type)` to `( array, type)` — the container argument is now passed
  explicitly

### 10.1.2

Various small improvements
