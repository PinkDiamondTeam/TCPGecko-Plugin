#ifdef DEBUG
#define FORCE_INLINE inline
#else
#define FORCE_INLINE __attribute__((always_inline)) inline
#endif
