# autoconf source script for generating configure

dnl The package_version file will be automatically synced to the git revision
dnl by the update_version script when configured in the repository, but will
dnl remain constant in tarball releases unless it is manually edited.
m4_define([CURRENT_VERSION],
          m4_esyscmd([ ./update_version 2>/dev/null || true
                       if test -e package_version; then
                           . ./package_version
                           printf "$PACKAGE_VERSION"
                       else
                           printf "unknown"
                       fi ]))

AC_INIT([rnnoise],[CURRENT_VERSION],[jmvalin@jmvalin.ca])
AC_CONFIG_SRCDIR([src/denoise.c])
AC_CONFIG_MACRO_DIR([m4])

AC_USE_SYSTEM_EXTENSIONS
AC_SYS_LARGEFILE

AM_INIT_AUTOMAKE([1.11 foreign no-define dist-zip subdir-objects])
AM_MAINTAINER_MODE([enable])

AC_C_INLINE

LT_INIT

m4_ifdef([AM_SILENT_RULES], [AM_SILENT_RULES([yes])])

AC_DEFINE([RNNOISE_BUILD], [], [This is a build of the library])

dnl Library versioning for libtool.
dnl Please update these for releases.
dnl CURRENT, REVISION, AGE
dnl - library source changed -> increment REVISION
dnl - interfaces added/removed/changed -> increment CURRENT, REVISION = 0
dnl - interfaces added -> increment AGE
dnl - interfaces removed -> AGE = 0

OP_LT_CURRENT=4
OP_LT_REVISION=1
OP_LT_AGE=4

AC_SUBST(OP_LT_CURRENT)
AC_SUBST(OP_LT_REVISION)
AC_SUBST(OP_LT_AGE)

CC_CHECK_CFLAGS_APPEND(
  [-pedantic -Wall -Wextra -Wno-sign-compare -Wno-parentheses -Wno-long-long])

# Platform-specific tweaks
case $host in
  *-mingw*)
    # -std=c89 causes some warnings under mingw.
    CC_CHECK_CFLAGS_APPEND([-U__STRICT_ANSI__])
    # We need WINNT>=0x501 (WindowsXP) for getaddrinfo/freeaddrinfo.
    # It's okay to define this even when HTTP support is disabled, as it only
    #  affects header declarations, not linking (unless we actually use some
    #  XP-only functions).
    AC_DEFINE_UNQUOTED(_WIN32_WINNT,0x501,
     [We need at least WindowsXP for getaddrinfo/freeaddrinfo])
    host_mingw=true
    ;;
esac
AM_CONDITIONAL(OP_WIN32, test "$host_mingw" = "true")

AC_ARG_ENABLE([assertions],
  AS_HELP_STRING([--enable-assertions], [Enable assertions in code]),,
  enable_assertions=no)

AS_IF([test "$enable_assertions" = "yes"], [
  AC_DEFINE([OP_ENABLE_ASSERTIONS], [1], [Enable assertions in code])
])

AC_ARG_ENABLE([examples],
  AS_HELP_STRING([--disable-examples], [Do not build example applications]),,
  enable_examples=yes)
AM_CONDITIONAL([OP_ENABLE_EXAMPLES], [test "$enable_examples" = "yes"])

AC_ARG_ENABLE([dnn-debug-float],
              AS_HELP_STRING([--enable-dnn-debug-float], [Use floating-point DNN computation everywhere]),,
  enable_dnn_debug_float=no)

AS_IF([test "$enable_dnn_debug_float" = "no"], [
       AC_DEFINE([DISABLE_DEBUG_FLOAT], [1], [Disable DNN debug float])
])

OPUS_X86_SSE4_1_CFLAGS='-msse4.1'
OPUS_X86_AVX2_CFLAGS='-mavx -mfma -mavx2'
AC_SUBST([OPUS_X86_SSE4_1_CFLAGS])
AC_SUBST([OPUS_X86_AVX2_CFLAGS])
AC_ARG_ENABLE([x86-rtcd],
  AS_HELP_STRING([--enable-x86-rtcd], [x86 rtcd]),,
  enable_x86_rtcd=no)
AM_CONDITIONAL([RNN_ENABLE_X86_RTCD], [test "$enable_x86_rtcd" = "yes"])

AS_IF([test "$enable_x86_rtcd" = "yes"], [
  AC_DEFINE([RNN_ENABLE_X86_RTCD], [1], [Enable x86 rtcd])
  AC_DEFINE([CPU_INFO_BY_ASM], [1], [RTCD from ASM only for now])
])

dnl AArch64: build the DNN kernels a second time with the dot product instructions
dnl (ARMv8.2 FEAT_DotProd) and pick between them at runtime.
OPUS_ARM_DOTPROD_CFLAGS='-march=armv8.2-a+dotprod'
AC_SUBST([OPUS_ARM_DOTPROD_CFLAGS])
AC_ARG_ENABLE([arm-rtcd],
  AS_HELP_STRING([--enable-arm-rtcd], [AArch64 rtcd (dot product instructions)]),,
  enable_arm_rtcd=no)

AS_IF([test "$enable_arm_rtcd" = "yes"], [
  AC_MSG_CHECKING([whether the compiler supports AArch64 dot product intrinsics with $OPUS_ARM_DOTPROD_CFLAGS])
  save_CFLAGS="$CFLAGS"
  CFLAGS="$CFLAGS $OPUS_ARM_DOTPROD_CFLAGS"
  AC_COMPILE_IFELSE([AC_LANG_PROGRAM([[
#include <arm_neon.h>
#if !defined(__aarch64__) && !defined(_M_ARM64)
#error not AArch64
#endif
#ifndef __ARM_FEATURE_DOTPROD
#error no dot product
#endif
  ]], [[
    int32x4_t acc = vdupq_n_s32(0);
    int8x16_t a = vdupq_n_s8(1);
    acc = vdotq_s32(acc, a, a);
    return vgetq_lane_s32(acc, 0);
  ]])], [AC_MSG_RESULT([yes])], [
    AC_MSG_RESULT([no])
    AC_MSG_ERROR([--enable-arm-rtcd needs an AArch64 compiler that supports $OPUS_ARM_DOTPROD_CFLAGS])
  ])
  CFLAGS="$save_CFLAGS"
  AC_DEFINE([RNN_ENABLE_ARM_RTCD], [1], [Enable AArch64 rtcd])
])
AM_CONDITIONAL([RNN_ENABLE_ARM_RTCD], [test "$enable_arm_rtcd" = "yes"])

AS_CASE(["$ac_cv_search_lrintf"],
  ["no"],[],
  ["none required"],[],
  [lrintf_lib="$ac_cv_search_lrintf"])

LT_LIB_M

AC_SUBST([lrintf_lib])

CC_ATTRIBUTE_VISIBILITY([default], [
  CC_FLAG_VISIBILITY([CFLAGS="${CFLAGS} -fvisibility=hidden"])
])

dnl Check for doxygen
AC_ARG_ENABLE([doc],
  AS_HELP_STRING([--disable-doc], [Do not build API documentation]),,
  [enable_doc=yes]
)

AS_IF([test "$enable_doc" = "yes"], [
  AC_CHECK_PROG([HAVE_DOXYGEN], [doxygen], [yes], [no])
  AC_CHECK_PROG([HAVE_DOT], [dot], [yes], [no])
],[
  HAVE_DOXYGEN=no
])

AM_CONDITIONAL([HAVE_DOXYGEN], [test "$HAVE_DOXYGEN" = "yes"])

AC_CONFIG_FILES([
  Makefile
  rnnoise.pc
  rnnoise-uninstalled.pc
  doc/Doxyfile
])
AC_CONFIG_HEADERS([config.h])
AC_OUTPUT

AC_MSG_NOTICE([
------------------------------------------------------------------------
  $PACKAGE_NAME $PACKAGE_VERSION: Automatic configuration OK.

    Assertions ................... ${enable_assertions}
    x86 RTCD ..................... ${enable_x86_rtcd}
    AArch64 RTCD ................. ${enable_arm_rtcd}

    Hidden visibility ............ ${cc_cv_flag_visibility}

    API code examples ............ ${enable_examples}
    API documentation ............ ${enable_doc}
------------------------------------------------------------------------
])
