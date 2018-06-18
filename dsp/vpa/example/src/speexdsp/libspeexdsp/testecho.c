#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "speex/speex_echo.h"
#include "speex/speex_preprocess.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>


//#define NN 256
//#define TAIL 1024
#define NN 512
#define TAIL 1024

static void interleave_echo_input(short *echo_in, short *echo_out, int num_speakers)
{
	int i, speak;
	for (speak=0; speak<num_speakers; speak++) {
		for (i=0; i<NN; i++) {
			echo_out[i*num_speakers+speak] = echo_in[speak*NN+i];
		}
	}
}

static void interleave_ref_input(short *ref_in, short *ref_out, int num_channels)
{
	int i, chan;
	for (chan=0; chan<num_channels; chan++) {
		for (i=0; i<NN; i++) {
			ref_out[i*num_channels+chan] = ref_in[chan*NN+i];
		}
	}
}

int main(int argc, char **argv)
{
   FILE *echo_fd[2] = {NULL, NULL}, *ref_fd = NULL, *e_fd = NULL;
   short echo_buf[NN*2], ref_buf[NN], e_buf[NN*2];
   short echo_buf_interleaved[NN*2];
   SpeexEchoState *st;
   SpeexPreprocessState *den;
   int sampleRate = 16000;
   int speaker_num;
   const char *output_filename = "output.pcm";

   /* argc larger than 4 is not supported by xt-run */
   if (argc == 3) {
      speaker_num = 1;
   } else if (argc == 4) {
      speaker_num = 2;
   } else {
      fprintf(stderr, "testecho mic_signal.sw speaker_signal.sw\n");
      fprintf(stderr, "or\n");
      fprintf(stderr, "testecho mic_signal.sw speaker_signal1.sw speaker_signal2.sw\n");
      exit(1);
   }

   if (speaker_num == 1) {
      ref_fd = fopen(argv[1],  "rb");
      echo_fd[0] = fopen(argv[2], "rb");
      e_fd = fopen(output_filename, "wb");
   } else {
      ref_fd = fopen(argv[1],  "rb");
      echo_fd[0] = fopen(argv[2], "rb");
      echo_fd[1] = fopen(argv[3], "rb");
      e_fd = fopen(output_filename, "wb");
   }

   st = speex_echo_state_init_mc(NN, TAIL, 1, speaker_num);
   den = speex_preprocess_state_init(NN, sampleRate);
   speex_echo_ctl(st, SPEEX_ECHO_SET_SAMPLING_RATE, &sampleRate);
   speex_preprocess_ctl(den, SPEEX_PREPROCESS_SET_ECHO_STATE, st);

   while (!feof(ref_fd) && !feof(echo_fd[0])
		   && (echo_fd[1] == NULL || !feof(echo_fd[1])))
   {
      fread(ref_buf, sizeof(short), NN, ref_fd);
      fread(echo_buf, sizeof(short), NN, echo_fd[0]);
      if (speaker_num == 2)
         fread(echo_buf+NN, sizeof(short), NN, echo_fd[1]);
      interleave_echo_input(echo_buf, echo_buf_interleaved, speaker_num);
      speex_echo_cancellation(st, ref_buf, echo_buf_interleaved, e_buf);
      speex_preprocess_run(den, e_buf);
      fwrite(e_buf, sizeof(short), NN, e_fd);
      printf(".");
   }
   speex_echo_state_destroy(st);
   speex_preprocess_state_destroy(den);
   fclose(e_fd);
   fclose(echo_fd[0]);
   if (speaker_num == 2)
      fclose(echo_fd[1]);
   fclose(ref_fd);
   return 0;
}

