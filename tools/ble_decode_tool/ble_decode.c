/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * ble_decode.c: Parse the txt text with opus encoded data uploaded to the mobile terminal via BLE, and decode it into output.wav.
 *
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "opus/opus.h"

#define FRAME_SIZE      320
#define LINE_OFFSET     9
#define IN_LINE_OFFSET  70

static int _OffestUseLinePos(FILE *p)
{
    int  count = 0;
    char str_line[1024]  = {0};
    while(!feof(p))
    {
        fgets(str_line,1024,p);
        if(count++ == LINE_OFFSET)
        break;
    }
    return 0;
}

int main(int argc, char **argv)
{
    char *inFile        = NULL;
    FILE *fin_decode    = NULL;
    FILE *fcache_decode = NULL;
    FILE *fout_decode   = NULL;

    int sample_rate =  16000;
    int channels    =  1;
    int err         =  0;

    short out[FRAME_SIZE] = {0};
    char  data[100]       = {0};
    char  buffer[200]     = {0};

    OpusDecoder *decoder = NULL;

    if(argc < 2) {
        printf("Input Parameter Error! Usage:decoder_ble <*.txt>!\n");
        exit(0);
    }

    inFile        = argv[1];
    fin_decode    = fopen(inFile,"rb");
    if(fin_decode == NULL) {
        printf("Fail to open %s file!Please check the file path!\n",argv[1]);
        return -1;
    }
    fcache_decode = fopen("./cache.txt","wb+");
    fout_decode   = fopen("./output.wav","wb");

    decoder = opus_decoder_create(sample_rate, channels, &err);
    _OffestUseLinePos(fin_decode);

    fseek(fin_decode ,IN_LINE_OFFSET, 1);
    fgets(buffer, 200, fin_decode);

    while(!feof(fin_decode)) {
        int j = 0;
        while(buffer[j] != '"') {
            fputc(buffer[j],fcache_decode);
            j++;
        }
        fputc('\n',fcache_decode);

        fseek(fin_decode,IN_LINE_OFFSET,1);
        fgets(buffer,200,fin_decode);
    }

    char nBytes = 40;
    fseek(fcache_decode,0,0);
    for(int i = 0; i < nBytes; i++) {
        fscanf(fcache_decode,"%x",(int *)&data[i]);
    }

    int count = 0;
    while(!feof(fcache_decode)) {
        int frame_size = opus_decode(decoder, data, nBytes, out, FRAME_SIZE, 0);
        if (frame_size <= 0) {
            printf ("Decoding to %d lines failed!Please check if the encoded data is correct!\n",count);
            return -1;
        }
        count++;
        fwrite(out, sizeof(short), FRAME_SIZE, fout_decode);

        for(int i = 0; i < nBytes; i++) {
            fscanf(fcache_decode,"%x",(int *)&data[i]);
        }
    }
    printf("The decoding is completed, and the decoded data is stored in output.wav , %d seconds in total!\n",count*20/1000);

    opus_decoder_destroy(decoder);

    fclose(fin_decode);
    fclose(fcache_decode);
    fclose(fout_decode);

    return 0;

}
