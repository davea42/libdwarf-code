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

/*  Checks the harmless error circular list sizing.
    dh_errors must never be non-null while dh_maxcount
    is zero: dwarf_insert_harmless_error() reads
    dh_errors[dh_next_to_use] and divides by dh_maxcount
    whenever dh_errors is set.  */

#include <config.h>
#include <limits.h> /* UINT_MAX */
#include <stdio.h>  /* printf() */
#include <stdlib.h> /* exit() */
#include <string.h> /* memset() */

#include "dwarf.h"
#include "libdwarf.h"
#include "libdwarf_private.h"
#include "dwarf_base_types.h"
#include "dwarf_opaque.h"
#include "dwarf_harmless.h"

static int errcount;

struct Dwarf_Debug_s dbgs;
Dwarf_Debug dbg = &dbgs;

static void
check_list_consistent(const char *msg)
{
    struct Dwarf_Harmless_s *dhp = &dbg->de_harmless_errors;

    if (dhp->dh_errors && !dhp->dh_maxcount) {
        printf("FAIL %s: dh_errors is set but dh_maxcount is 0\n",
            msg);
        ++errcount;
    }
}
/*  A request we cannot honor must leave the list turned
    off, not half built. */
static void
test_wrapping_size(void)
{
    unsigned prev = 0;

    memset(dbg,0,sizeof(*dbg));
    dbg->de_magic = DBG_IS_VALID;
    _dwarf_harmless_init(&dbg->de_harmless_errors,
        DW_HARMLESS_ERROR_CIRCULAR_LIST_DEFAULT_SIZE);
    check_list_consistent("default size");
    prev = dwarf_set_harmless_error_list_size(dbg,UINT_MAX);
    if (prev != DW_HARMLESS_ERROR_CIRCULAR_LIST_DEFAULT_SIZE) {
        printf("FAIL wrapping size: previous size reported %u, "
            "expected %u\n",
            prev,
            (unsigned)DW_HARMLESS_ERROR_CIRCULAR_LIST_DEFAULT_SIZE);
        ++errcount;
    }
    check_list_consistent("wrapping size");
    /*  Reads dh_errors[0] if dh_errors is set. */
    dwarf_insert_harmless_error(dbg,(char *)"a harmless error");
    check_list_consistent("insert after wrapping size");
    _dwarf_harmless_cleanout(&dbg->de_harmless_errors);
}
/*  An ordinary resize must keep the list usable. */
static void
test_ordinary_size(void)
{
    const char *msgs[4];
    unsigned    newcount = 0;
    int         res = 0;
    unsigned int osize = 0;

    memset(dbg,0,sizeof(*dbg));
    dbg->de_magic = DBG_IS_VALID;
    memset(msgs,0,sizeof(msgs));
    _dwarf_harmless_init(&dbg->de_harmless_errors,
        DW_HARMLESS_ERROR_CIRCULAR_LIST_DEFAULT_SIZE);
    dwarf_set_harmless_error_list_size(dbg,3);
    check_list_consistent("size 3");
    dwarf_insert_harmless_error(dbg,(char *)"a harmless error");
    res = dwarf_get_harmless_error_list(dbg,4,msgs,&newcount);
    if (res != DW_DLV_OK) {
        printf("FAIL size 3: dwarf_get_harmless_error_list "
            "returned %d, expected DW_DLV_OK\n",res);
        ++errcount;
    } else if (newcount != 1 || !msgs[0] ||
        strcmp(msgs[0],"a harmless error")) {
        printf("FAIL size 3: the inserted error did not come "
            "back, count %u\n",newcount);
        ++errcount;
    }
    osize = dwarf_set_harmless_error_list_size(dbg,100);
    if (osize != 3) {
        printf("FAIL osize: dwarf_get_harmless_error_list "
            "returned %u, expected 3\n",osize);
        ++errcount;
    }
    osize = dwarf_set_harmless_error_list_size(dbg,99);
    if (osize != 100) {
        printf("FAIL osize: dwarf_get_harmless_error_list "
            "returned %u, expected 100\n",osize);
        ++errcount;
    }
    _dwarf_harmless_cleanout(&dbg->de_harmless_errors);
}
int main(void)
{
    test_wrapping_size();
    test_ordinary_size();
    if (errcount) {
        exit(EXIT_FAILURE);
    }
    exit(0);
}
