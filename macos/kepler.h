
#ifndef KPAPI_H
#define KPAPI_H

#ifdef MTKEPLER_STATIC_DEFINE
#  define KPAPI
#  define MTKEPLER_NO_EXPORT
#else
#  ifndef KPAPI
#    ifdef MTKepler_EXPORTS
        /* We are building this library */
#      define KPAPI __attribute__((visibility("default")))
#    else
        /* We are using this library */
#      define KPAPI __attribute__((visibility("default")))
#    endif
#  endif

#  ifndef MTKEPLER_NO_EXPORT
#    define MTKEPLER_NO_EXPORT __attribute__((visibility("hidden")))
#  endif
#endif

#ifndef MTKEPLER_DEPRECATED
#  define MTKEPLER_DEPRECATED __attribute__ ((__deprecated__))
#endif

#ifndef MTKEPLER_DEPRECATED_EXPORT
#  define MTKEPLER_DEPRECATED_EXPORT KPAPI MTKEPLER_DEPRECATED
#endif

#ifndef MTKEPLER_DEPRECATED_NO_EXPORT
#  define MTKEPLER_DEPRECATED_NO_EXPORT MTKEPLER_NO_EXPORT MTKEPLER_DEPRECATED
#endif

/* NOLINTNEXTLINE(readability-avoid-unconditional-preprocessor-if) */
#if 0 /* DEFINE_NO_DEPRECATED */
#  ifndef MTKEPLER_NO_DEPRECATED
#    define MTKEPLER_NO_DEPRECATED
#  endif
#endif

#endif /* KPAPI_H */
