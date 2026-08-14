/* HDS RTOS
 * Copyright 2026 by HDS OS d.o.o.
 */

/*
 * RTOS Kernel Linker Sections (GNU ld)
 *
 * Usage: add one line inside your SECTIONS { } block (after .bss):
 *
 *   INCLUDE "path/to/kernel_sections.ld"
 *
 * Sections inherit the memory region from the surrounding context,
 * so no REGION_ALIAS or specific memory region name is required.
 *
 * User-overridable symbols (define BEFORE the INCLUDE to override):
 *   __kernel_data_region_size         (must be power of 2)
 *   __kernel_shared_data_size         (must be power of 2, only used if IPC)
 *   __kernel_stack_pool_region_size   (must be power of 2, >= 2048)
 *   __kernel_guard_subregion          (subregions 0..N-1 for data, N guard, N+1..7 MSP)
 *
 * IMPORTANT: In case of GNU ld errors requiring a literal value for ALIGN()
 * you must update them below to match the constants for their section's respective sizes
 */

/* Defaults - user can override by defining these symbols before INCLUDE or override the default values below */
PROVIDE(__kernel_data_region_size = 8192);
PROVIDE(__kernel_stack_pool_region_size = 8192);
PROVIDE(__kernel_guard_subregion = 5);

/* Auto-calculated minimal size for metadata about the stack pool */
PROVIDE(__kernel_stack_pool_meta_size = __kernel_stack_pool_region_size / 2048);
PROVIDE(__kernel_stack_pool_meta_region_size = (__kernel_stack_pool_meta_size < 4) ? 4 : __kernel_stack_pool_meta_size);

/* Validate user-overridable region sizes early. */
ASSERT(__kernel_data_region_size > 0 && ((__kernel_data_region_size & (__kernel_data_region_size - 1)) == 0),
       "RTOS: __kernel_data_region_size must be a power of 2")
ASSERT(__kernel_stack_pool_region_size > 0 && ((__kernel_stack_pool_region_size & (__kernel_stack_pool_region_size - 1)) == 0),
       "RTOS: __kernel_stack_pool_region_size must be a power of 2")
ASSERT(__kernel_stack_pool_region_size >= 2048,
       "RTOS: __kernel_stack_pool_region_size must be at least 2048 bytes")
ASSERT(__kernel_stack_pool_meta_size > 0 && ((__kernel_stack_pool_meta_size & (__kernel_stack_pool_meta_size - 1)) == 0),
       "RTOS: __kernel_stack_pool_meta_size must be a power of 2 and at least 1 byte")

.kernel_stack_pool_meta (NOLOAD) : ALIGN(4)
{
    __kernel_stack_pool_meta_start = .;
    *(.kernel_stack_pool_meta .kernel_stack_pool_meta.*)
    __kernel_stack_pool_meta_content_end = .;

    /* Reserve full metadata region for stack-pool occupancy map (min 4 bytes, word-friendly). */
    . = __kernel_stack_pool_meta_start + __kernel_stack_pool_meta_region_size;
}

__kernel_stack_pool_meta_end = __kernel_stack_pool_meta_start + __kernel_stack_pool_meta_region_size;

ASSERT(__kernel_stack_pool_meta_content_end <= __kernel_stack_pool_meta_end,
       "RTOS: stack pool metadata overflows configured metadata region")

.kernel_stack_pool (NOLOAD) : ALIGN(__kernel_stack_pool_region_size)
{
    __kernel_stack_pool_start = .;
    *(.kernel_stack_pool .kernel_stack_pool.*)
    __kernel_stack_pool_content_end = .;

    /* Reserve full pool region to keep it contiguous and MPU-friendly. */
    . = __kernel_stack_pool_start + __kernel_stack_pool_region_size;
}

__kernel_stack_pool_end = __kernel_stack_pool_start + __kernel_stack_pool_region_size;

ASSERT(__kernel_stack_pool_content_end <= __kernel_stack_pool_end,
       "RTOS: stack pool content overflows configured stack pool region")

.kernel_data (NOLOAD) : ALIGN(__kernel_data_region_size)
{
    __kernel_data_start = .;
    *(.kernel_data .kernel_data.*)
    __kernel_data_content_end = .;

    /* Reserve the full region (data + guard + handler stack) */
    . = __kernel_data_start + __kernel_data_region_size;
}

__kernel_data_end = __kernel_data_start + __kernel_data_region_size;
__kernel_handler_stack_top = __kernel_data_end;

/* Guard boundary: data must not grow past subregion N */
__kernel_data_guard_boundary = __kernel_data_start + (__kernel_data_region_size / 8) * __kernel_guard_subregion;

ASSERT(__kernel_data_content_end <= __kernel_data_guard_boundary,
       "RTOS: kernel data overflows into guard subregion")
