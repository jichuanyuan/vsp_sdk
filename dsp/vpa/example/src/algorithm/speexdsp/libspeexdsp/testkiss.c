#define FIXED_POINT
//#define FLOATING_POINT

#include <stdio.h>
#include "kiss_fft.h"

#define Q 15
int FLOAT_2_QN(float f)
{
	return (int)(f * (1 << Q));
}

float QN_2_FLOAT(int i)
{
	return (float)i / (1 << Q);
}

int main(int argc, const char *argv[])
{
	kiss_fft_cfg fft_cfg;
	int nfft_exp = 4;
	int nfft = 1 << nfft_exp;
	int inverse_fft = 0;
	size_t lenmem;
	void *mem;
	kiss_fft_cpx in[20];
	kiss_fft_cpx out[20];
	int i;

	fft_cfg = kiss_fft_alloc(nfft, inverse_fft, NULL, NULL);

	for (i = 0; i < nfft; i++) {
#ifdef FIXED_POINT
		in[i].r = FLOAT_2_QN(0.1/(i+1));
		in[i].i = FLOAT_2_QN(0.1/(i+1));
#else
		in[i].r = 0.1/(i+1);
		in[i].i = 0.1/(i+1);
#endif
	}
	kiss_fft(fft_cfg, in, out);

	for (i = 0; i < nfft; i++) {
#ifdef FIXED_POINT
		if (inverse_fft == 0)
			printf("%f, %f\n", QN_2_FLOAT(out[i].r<<nfft_exp), QN_2_FLOAT(out[i].i<<nfft_exp));
		else
			printf("%f, %f\n", QN_2_FLOAT(out[i].r>>nfft_exp), QN_2_FLOAT(out[i].i>>nfft_exp));
#else
		printf("%f, %f\n", out[i].r, out[i].i);
#endif
	}
	printf("\n");

	return 0;
}
