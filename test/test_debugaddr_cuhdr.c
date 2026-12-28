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

/*  Regression test for dwarf_next_cu_header_e() NULL/error handling
    and dwarf_debug_addr_table() DWARF4 address_size validation. */

#include <config.h>
#include <fcntl.h>  /* open() */
#include <stdio.h>  /* printf() */
#include <stdlib.h> /* exit() */
#include <string.h> /* memset() */
#ifdef HAVE_UNISTD_H
#include <unistd.h> /* close() */
#endif
#ifdef _WIN32
#include <io.h>
#endif

#ifndef O_BINARY
#define O_BINARY 0
#endif

#include "dwarf.h"
#include "libdwarf.h"
#include "libdwarf_private.h"
#include "dwarf_base_types.h"
#include "dwarf_opaque.h"

static int errcount;

static void
test_null_dbg(void)
{
    Dwarf_Half ver = 0;
    Dwarf_Half offsz = 0;
    Dwarf_Half addrsz = 0;
    Dwarf_Error err = 0;
    int res = 0;

    res = dwarf_next_cu_header_e(NULL, TRUE, NULL, NULL,
        &ver, NULL, &addrsz, &offsz, NULL, NULL, NULL, NULL, NULL,
        &err);
    if (res != DW_DLV_ERROR) {
        printf("FAIL test_null_dbg: expected DW_DLV_ERROR, got %d\n",
            res);
        ++errcount;
    }
}

static void
test_null_out_ptrs_and_noentry(const char *objpath)
{
    int fd = -1;
    int res = 0;
    Dwarf_Debug dbg = 0;
    Dwarf_Error err = 0;
    Dwarf_Half ver = DW_CU_VERSION4;
    Dwarf_Half offsz = 4;
    Dwarf_Half addrsz = 0;
    Dwarf_Die cu_die = 0;

    fd = open(objpath, O_RDONLY | O_BINARY);
    if (fd < 0) {
        printf("FAIL open %s\n", objpath);
        ++errcount;
        return;
    }
    res = dwarf_init_b(fd, DW_GROUPNUMBER_ANY, 0, 0, &dbg, &err);
    if (res != DW_DLV_OK) {
        printf("FAIL dwarf_init_b: res=%d\n", res);
        close(fd);
        ++errcount;
        return;
    }
    /*  DW_DLV_NO_ENTRY must not copy caller's stale version/address
        size values into dbg->de_debug_addr_*. */
    res = dwarf_next_cu_header_e(dbg, FALSE, NULL, NULL,
        &ver, NULL, &addrsz, &offsz, NULL, NULL, NULL, NULL, NULL,
        &err);
    if (res != DW_DLV_NO_ENTRY) {
        printf("FAIL noentry: expected DW_DLV_NO_ENTRY, got %d\n",
            res);
        ++errcount;
    }
    if (dbg->de_debug_addr_version != 0 ||
        dbg->de_debug_addr_address_size != 0) {
        printf("FAIL noentry: de_debug_addr_* modified (%u, %u)\n",
            (unsigned)dbg->de_debug_addr_version,
            (unsigned)dbg->de_debug_addr_address_size);
        ++errcount;
    }
    /*  NULL optional out-pointers must succeed on a valid CU. */
    res = dwarf_next_cu_header_e(dbg, TRUE, &cu_die, NULL,
        NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, &err);
    if (res != DW_DLV_OK) {
        printf("FAIL null out ptrs: expected DW_DLV_OK, got %d\n",
            res);
        ++errcount;
    } else {
        if (!dbg->de_debug_addr_version ||
            !dbg->de_debug_addr_offset_size ||
            !dbg->de_debug_addr_address_size) {
            printf("FAIL null out ptrs: de_debug_addr_* not set\n");
            ++errcount;
        }
        dwarf_dealloc_die(cu_die);
    }
    dwarf_finish(dbg);
    close(fd);
}

static void
test_debug_addr_zero_addrsize(void)
{
    static Dwarf_Small dummy[16];
    struct Dwarf_Debug_s dbg_s;
    Dwarf_Debug dbg = &dbg_s;
    Dwarf_Debug_Addr_Table tab = 0;
    Dwarf_Unsigned length = 0;
    Dwarf_Unsigned addr_base = 0;
    Dwarf_Unsigned entry_count = 0;
    Dwarf_Unsigned next_off = 0;
    Dwarf_Half tver = 0;
    Dwarf_Small taddrsz = 0;
    Dwarf_Error err = 0;
    int res = 0;

    memset(dbg, 0, sizeof(*dbg));
    dbg->de_magic = DBG_IS_VALID;
    dbg->de_debug_addr_version = DW_CU_VERSION4;
    dbg->de_debug_addr_offset_size = 4;
    dbg->de_debug_addr_address_size = 0;
    dbg->de_debug_addr.dss_data = dummy;
    dbg->de_debug_addr.dss_size = sizeof(dummy);
    dbg->de_debug_addr.dss_index = 1;

    res = dwarf_debug_addr_table(dbg, 0, &tab, &length, &tver,
        &taddrsz, &addr_base, &entry_count, &next_off, &err);
    if (res != DW_DLV_ERROR) {
        printf("FAIL zero addrsize: expected DW_DLV_ERROR, got %d\n",
            res);
        ++errcount;
    } else if (err) {
        if (dwarf_errno(err) != DW_DLE_ADDRESS_SIZE_ERROR) {
            printf("FAIL zero addrsize: unexpected errno %llu\n",
                (unsigned long long)dwarf_errno(err));
            ++errcount;
        }
        dwarf_dealloc_error(dbg, err);
    }
}

int
main(int argc, char **argv)
{
    char pathbuf[1024];
    const char *basedir = ".";
    int i = 0;

    /* If 0, use env var (see test/Makefile.am) */
    if (argc > 1) {
        for (i = 1; i + 1 < argc; ++i) {
            if (strcmp(argv[i], "-f") == 0) {
                basedir = argv[i + 1];
            }
        }
    } else {
        /* env var should be set with base path of code */
        basedir = getenv("DWTOPSRCDIR");
    }
    snprintf(pathbuf, sizeof(pathbuf),
        "%s/test/testuriLE64ELf.testme",
        basedir);
    test_null_dbg();
    test_null_out_ptrs_and_noentry(pathbuf);
    test_debug_addr_zero_addrsize();
    if (errcount) {
        exit(EXIT_FAILURE);
    }
    exit(0);
}
