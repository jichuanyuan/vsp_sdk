#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "minilzo.h"

#define HEAP_ALLOC(var,size) \
	lzo_align_t __LZO_MMODEL var[((size)+(sizeof(lzo_align_t)-1)) / sizeof(lzo_align_t)]
static HEAP_ALLOC(wrkmem, LZO1X_1_MEM_COMPRESS);

static unsigned long simple_strtoul(const char *cp,char **endp,unsigned int base)
{
	unsigned long result = 0,value;

	if (*cp == '0') {
		cp++;
		if ((*cp == 'x') && isxdigit(cp[1])) {
			base = 16;
			cp++;
		}
		if (!base) {
			base = 8;
		}
	}
	if (!base) {
		base = 10;
	}
	while (isxdigit(*cp) && (value = isdigit(*cp) ? *cp-'0' : (islower(*cp)
					? toupper(*cp) : *cp)-'A'+10) < base) {
		result = result*base + value;
		cp++;
	}
	if (endp)
		*endp = (char *)cp;
	return result;
}

static void help(void)
{
	printf("./compress inputfile outputfile packagesize(unit of KB)\n\n");
}

#define MAX_FIRMWARE_SIZE 1024 * 1024 * 8

static lzo_byte in[1024 * 1024 * 1];
static lzo_byte out[1024 * 1024 * 1];
static lzo_byte buffer[MAX_FIRMWARE_SIZE];
int main(int argc, char* argv[])
{
	lzo_uint in_len;
	lzo_uint out_len;
	char *inputfile = argv[1];
	char *outputfile = argv[2];
	unsigned int argv_3 = simple_strtoul((const char *)argv[3], NULL, 10);
	lzo_uint package_size = argv_3 * 1024;

	int cm_count = 0;

	if (argc < 4) {
		help();
    	goto exit;
	}

	FILE *file_r;
	file_r = fopen(inputfile, "rb");
	int len = MAX_FIRMWARE_SIZE;
	int ret = fread(buffer, 1, len, file_r);
	printf("inputfile len = %d\n", ret);

	FILE *file_w;
	file_w = fopen(outputfile, "w+");
	if (file_w == 0) {
		printf("file_w open err.\n");
		goto close;
	}

	if (lzo_init() != LZO_E_OK)
	{
		printf("internal error - lzo_init() failed !!!\n");
		printf("(this usually indicates a compiler bug - try recompiling\nwithout optimizations, and enable '-DLZO_DEBUG' for diagnostics)\n");
		return 3;
	}

	in_len = package_size;
	lzo_memset(in, 0, in_len);

	int count = ret / package_size;
	for (int i = 0; i < count; i++)
	{
		memcpy(in, buffer + i*package_size, package_size);

		int r = lzo1x_1_compress(in, in_len, out, &out_len, wrkmem);
		if (r == LZO_E_OK)
			printf("[%d]compressed %lu bytes into %lu bytes\n",
			i, (unsigned long)in_len, (unsigned long)out_len);
		else
		{
			/* this should NEVER happen */
			printf("internal error - compression failed: %d\n", r);
			return 2;
		}

		if (out_len >= package_size)
		{
			printf("### out_len >= package_size\n");
		}
		cm_count = cm_count + out_len;
	    fwrite("LZOO", 1, 4, file_w);
		fwrite(&out_len, 1, sizeof(lzo_uint), file_w);
		fwrite(out, 1, out_len, file_w);
	}

	printf("cm_count = %d\n", cm_count);
close:
    fclose(file_r);
    fclose(file_w);

exit:
	exit(0);

	return 0;
}
