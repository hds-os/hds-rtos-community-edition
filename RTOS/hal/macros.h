// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

/// @file
/// @brief Compiler-specific attributes: naked ISRs, forced inlining, and noreturn.

#if defined(__IAR_SYSTEMS_ICC__)
    #define NAKED __naked
    #define FORCE_INLINE _Pragma("inline=forced") inline
    #define NO_RETURN __noreturn
#else
    #define NAKED __attribute__((naked))
    #define FORCE_INLINE inline __attribute__((always_inline))
    #define NO_RETURN __attribute__((noreturn))
#endif
