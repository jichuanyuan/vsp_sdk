/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 NationalChip Co., Ltd
 * All Rights Reserved!
 *
 * malloc_test.c: Feed LED frames to vsp
 *
 */

#include <stdlib.h>
#include <string.h>

#include <base/base_printf.h>

#include <vsp_context.h>

#include <fakelibc.h>

int malloc_test(VSP_CONTEXT *context)
{
    if (NULL == context || 0 == context->ctx_header->tmp_buffer_size) return -1;

    static int first = 0;
    if ( 0 == first ) {
        tmp_heap_init((void *)context->ctx_header->tmp_buffer, context->ctx_header->tmp_buffer_size);
        first = 1;
    }
    
    void *tmp = tmp_malloc(1024*50);
    if (NULL == tmp) {
        printf("Malloc 1024*50 Failed!\n");
    }
    else {
        memset(tmp, 0, 1024*50);
        printf("Malloc 1024*50 Success\n");
    }
    tmp_free(tmp);

    return 0;
}

