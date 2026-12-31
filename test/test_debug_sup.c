/*
Copyright (c) 2026, David Anderson
All rights reserved.

Redistribution and use in source and binary forms, with
or without modification, are permitted provided that the
following conditions are met:

    Redistributions of source code must retain the above
    copyright notice, this list of conditions and the following
    disclaimer.

    Redistributions in binary form must reproduce the above
    copyright notice, this list of conditions and the following
    disclaimer in the documentation and/or other materials
    provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR
CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/*  Regression test for dwarf_get_debug_sup() output pointer check. */

#include <config.h>
#include <stdio.h>  /* printf() */
#include <stdlib.h> /* exit() */
#include <string.h> /* memcpy() memset() */

#include "dwarf.h"
#include "libdwarf.h"
#include "libdwarf_private.h"
#include "dwarf_base_types.h"
#include "dwarf_opaque.h"

static int errcount;


/*  Faking it here. endianness matters to the
    version field. */
static void
copy_bytes(void *dst, const void *src, unsigned long len)
{
    memcpy(dst, src, (size_t)len);
}

static void
init_debug_sup(struct Dwarf_Debug_s *dbg_s,
    Dwarf_Small *sec,
    Dwarf_Unsigned size)
{
    memset(dbg_s, 0, sizeof(*dbg_s));
    dbg_s->de_magic = DBG_IS_VALID;
    dbg_s->de_copy_word = copy_bytes;
    dbg_s->de_debug_sup.dss_data = sec;
    dbg_s->de_debug_sup.dss_size = size;
    dbg_s->de_debug_sup.dss_index = 1;
}

static void
test_null_out_ptr(void)
{
    static Dwarf_Small sec[] = {
    /*  So here we deal with the endinness of version,
        since copy_bytes is not doing it.
        The bug with endianness intruduced in
        github PR #403 (this test source
        new from that PR).
    */
#ifdef WORDS_BIGENDIAN
        0x00, 0x05, 0x01, 'a', 0x00, 0x01, 0x42
#else
        0x05, 0x00, 0x01, 'a', 0x00, 0x01, 0x42
#endif
    };
    struct Dwarf_Debug_s dbg_s;
    Dwarf_Half ver = 0;
    char *fname = 0;
    Dwarf_Unsigned clen = 0;
    Dwarf_Small *cptr = 0;
    Dwarf_Error err = 0;
    int res = 0;

    init_debug_sup(&dbg_s, sec, sizeof(sec));
    res = dwarf_get_debug_sup(&dbg_s, &ver, NULL, &fname, &clen,
        &cptr, &err);
    if (res != DW_DLV_OK) {
        printf("FAIL test_null_out_ptr: expected DW_DLV_OK, got %d\n",
            res);
        ++errcount;
        return;
    }
    if (ver != 5 || clen != 1 || !cptr || cptr[0] != 0x42) {
        /*  This to help debugging if something wrong. */
        printf("FAIL test_null_out_ptr: unexpected fields\n");
        printf("ver %u\n",ver);
        printf("clen %lu\n",(unsigned long)clen);
        printf("cptr 0x%lx\n",(unsigned long)cptr);
        if (cptr) {
            printf("cptr[0] 0x%x\n",cptr[0]);
        }
        ++errcount;
    }
}

static void
test_zero_and_nonzero_val(void)
{
    static Dwarf_Small sec_zero[] = {
        0x05, 0x00, 0x00, 'a', 0x00, 0x01, 0x42
    };
    static Dwarf_Small sec_one[] = {
        0x05, 0x00, 0x01, 'a', 0x00, 0x01, 0x42
    };
    struct Dwarf_Debug_s dbg_s;
    Dwarf_Half ver = 0;
    Dwarf_Small is_supp = 99;
    char *fname = 0;
    Dwarf_Unsigned clen = 0;
    Dwarf_Small *cptr = 0;
    Dwarf_Error err = 0;
    int res = 0;

    init_debug_sup(&dbg_s, sec_zero, sizeof(sec_zero));
    res = dwarf_get_debug_sup(&dbg_s, &ver, &is_supp, &fname, &clen,
        &cptr, &err);
    if (res != DW_DLV_OK || is_supp != 0) {
        printf("FAIL zero val: res=%d is_supp=%u (expected 0)\n",
            res, (unsigned)is_supp);
        ++errcount;
    }

    is_supp = 0;
    init_debug_sup(&dbg_s, sec_one, sizeof(sec_one));
    res = dwarf_get_debug_sup(&dbg_s, &ver, &is_supp, &fname, &clen,
        &cptr, &err);
    if (res != DW_DLV_OK || is_supp != 1) {
        printf("FAIL nonzero val: res=%d is_supp=%u (expected 1)\n",
            res, (unsigned)is_supp);
        ++errcount;
    }
}

int
main(void)
{
    test_null_out_ptr();
    test_zero_and_nonzero_val();
    if (errcount) {
        exit(EXIT_FAILURE);
    }
    exit(0);
}
