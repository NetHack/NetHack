/* $NHDT-Header: NetHack 5.0 qt_pre.h 2026/06/20_22:26:43 NetHack-5.0:1.12 $ */
/* Copyright (c) Michael Allison 2020. */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * qt_pre.h -- undefine some nethack macros which conflict with Qt headers.
 *
 * #include after "hack.h", before <Qt.../Qt...>.
 */

#undef C // conflicts with Qt6 header
#undef Invisible
#undef Warning
#undef msleep
#undef wizard
#undef min
#undef max

#ifdef NOT_C99
# ifdef NEED_INDEX
#  undef index
# endif
# ifdef NEED_RINDX
#  undef rindex
# endif
#endif

#if defined(__clang__) && (defined(__aarch64__) || defined(__arm64__))
# include <arm_acle.h>
#endif

#if defined(__cplusplus)

# ifdef __clang__
#  pragma clang diagnostic push
# endif
# ifdef __GNUC__
#  pragma GCC diagnostic push
# endif
/* the diagnostic pop is in qt_post.h */

# ifdef __clang__
/* disable warnings for shadowed names; some of the Qt prototypes use
   placeholder argument names which conflict with nethack variables
   ('u' and 'flags') */
#  pragma clang diagnostic ignored "-Wshadow"
# elif defined(__GNUC__)
#  pragma GCC diagnostic ignored "-Wshadow"
# endif

# include <QtGlobal>

/* QFontMetrics::width was deprecated in Qt 5.11 */
# if QT_VERSION < QT_VERSION_CHECK(5, 11, 0)
#  define QFM_WIDTH(foo) width(foo)
# else
#  define QFM_WIDTH(foo) horizontalAdvance(foo)
# endif

# if __cplusplus >= 202002L
/* c++20 or newer */
#  if QT_VERSION < 0x060000
/*
 * qt5/QtWidgets/qsizepolicy.h
 * Qt5 header file issue under c++ 20
 *
 * warning: bitwise operation between different enumeration types 
 * ‘QSizePolicy::Policy’ and ‘QSizePolicy::PolicyFlag’
 * is deprecated [-Wdeprecated-enum-enum-conversion]
 */
#   if defined(__GNUC__)
#    pragma GCC diagnostic ignored "-Wdeprecated-enum-enum-conversion"
#   endif
#   if defined(__clang__)
#    pragma clang diagnostic ignored "-Wdeprecated-enum-enum-conversion"
#   endif
#  endif /* QT_VERSION < 0x060000 */
# endif  /* __cplusplus >= 202002L */
#endif   /* __cplusplus */

/*qt_pre.h*/
