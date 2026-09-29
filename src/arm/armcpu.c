/* Copyright (c) 2018-2019 Mozilla
                 2023 Amazon
                 2026 Mooneer Salem */
/* Adapted from Opus's dnn/arm and celt/arm code. */
/*
   Redistribution and use in source and binary forms, with or without
   modification, are permitted provided that the following conditions
   are met:

   - Redistributions of source code must retain the above copyright
   notice, this list of conditions and the following disclaimer.

   - Redistributions in binary form must reproduce the above copyright
   notice, this list of conditions and the following disclaimer in the
   documentation and/or other materials provided with the distribution.

   THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
   ``AS IS'' AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
   LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
   A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION OR
   CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
   EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
   PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
   PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
   LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
   NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
   SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/* Runtime detection of the AArch64 dot product instructions (SDOT/UDOT, ARMv8.2's
   FEAT_DotProd), which the int8 DNN kernels in vec_neon.h use when available. */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "cpu_support.h"

#ifdef RNN_ENABLE_ARM_RTCD

#ifdef FUZZING
#include <stdlib.h>
#endif

#if defined(__linux__) || defined(__ANDROID__)
# include <sys/auxv.h>
# ifndef HWCAP_ASIMDDP
#  define HWCAP_ASIMDDP (1 << 20)
# endif
static int rnn_cpu_has_dotprod(void)
{
    return (getauxval(AT_HWCAP) & HWCAP_ASIMDDP) != 0;
}
#elif defined(__FreeBSD__) || defined(__OpenBSD__)
# include <sys/auxv.h>
# ifndef HWCAP_ASIMDDP
#  define HWCAP_ASIMDDP (1 << 20)
# endif
static int rnn_cpu_has_dotprod(void)
{
    unsigned long hwcap = 0;
    elf_aux_info(AT_HWCAP, &hwcap, sizeof(hwcap));
    return (hwcap & HWCAP_ASIMDDP) != 0;
}
#elif defined(__APPLE__)
# include <sys/types.h>
# include <sys/sysctl.h>
static int rnn_cpu_has_dotprod(void)
{
    int value = 0;
    size_t size = sizeof(value);
    return sysctlbyname("hw.optional.arm.FEAT_DotProd", &value, &size, NULL, 0) == 0 && value != 0;
}
#elif defined(_WIN32)
# define WIN32_LEAN_AND_MEAN
# include <windows.h>
# ifndef PF_ARM_V82_DP_INSTRUCTIONS_AVAILABLE
#  define PF_ARM_V82_DP_INSTRUCTIONS_AVAILABLE 43
# endif
static int rnn_cpu_has_dotprod(void)
{
    return IsProcessorFeaturePresent(PF_ARM_V82_DP_INSTRUCTIONS_AVAILABLE) != 0;
}
#else
static int rnn_cpu_has_dotprod(void)
{
    return 0;
}
#endif

static int rnn_select_arch_impl(void)
{
#if defined(__ARM_FEATURE_DOTPROD)
    /* Already built with the dot product instructions everywhere; see dnn_arm.h. */
    return 0;
#else
    return rnn_cpu_has_dotprod() ? 1 : 0;
#endif
}

int rnn_select_arch(void) {
    int arch = rnn_select_arch_impl();
#ifdef FUZZING
    /* Randomly downgrade the architecture. */
    arch = rand()%(arch+1);
#endif
    return arch;
}

#endif
