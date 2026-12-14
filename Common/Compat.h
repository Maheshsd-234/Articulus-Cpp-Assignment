#ifndef Compat_h
#define Compat_h

// Visual Studio 2013 (and older) has no C99 snprintf; it provides _snprintf instead.
#if defined(_MSC_VER) && _MSC_VER < 1900
#define snprintf _snprintf
#endif

#endif // Compat_h
