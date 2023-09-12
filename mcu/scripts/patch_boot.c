#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/stat.h>

#define BOOT_HEADER_SIZE 32

/* 32字节长boot文件头 */
struct boot_header {
	uint16_t chip_id;
	uint8_t  chip_type;
	uint8_t  chip_version;

	uint16_t boot_delay;
	uint8_t  baudrate;
	uint8_t  reserved;

	uint32_t stage1_size;
	uint32_t stage2_baud_rate;
	uint32_t stage2_size;
	uint32_t stage2_checksum;
	uint8_t  resv[8];
};

static int32_t is_little_endian(void)
{
	uint32_t a = 0x11223344;
	uint8_t *p = (unsigned char *)&a;

	return (*p == 0x44) ? 1 : 0;
}

static uint32_t switch_endian(uint32_t v)
{
	return (((v >> 0) & 0xff) << 24) | (((v >> 8) & 0xff) << 16) | (((v >> 16) & 0xff) << 8) | (((v >> 24) & 0xff) << 0);
}

static uint32_t be32_to_cpu(uint32_t v)
{
	if (is_little_endian())
		return switch_endian(v);
	else
		return v;
}

static uint32_t cpu_to_be32(uint32_t v)
{
	if (is_little_endian())
		return switch_endian(v);
	else
		return v;
}

#define CMD_MODIFY_STAGE2 0xffff0001

static int32_t modify_stage2(const char *filename, uint32_t stage1_len)
{
	FILE *fp;
	uint8_t header[32];
	struct boot_header *pheader = (struct boot_header *)header;
	uint32_t boot_size, stage1_size, stage2_size, checksum;
	struct stat statbuf;
	unsigned char *stage2;
	int32_t i;

	stat(filename,&statbuf);
	boot_size = statbuf.st_size;

	if (boot_size == 0) {
		printf("invalid file size, %s!\n", filename);
		return -1;
	}

	fp = fopen(filename, "rb+");
	if (!fp) {
		printf("open file %s error\n", filename);
	}

	if (fread(header, BOOT_HEADER_SIZE, 1, fp) != 1) {
		printf("Read boot header error!\n");
		fclose(fp);
		return -1;
	}

	if (stage1_len) {
		stage1_size = stage1_len;
		pheader->stage1_size = cpu_to_be32(stage1_size);
	} else
		stage1_size = be32_to_cpu(pheader->stage1_size);

	stage2_size = boot_size - BOOT_HEADER_SIZE - stage1_size;
	stage2 = malloc(stage2_size);
	if (!stage2) {
		printf ("malloc failed, size : %d\n", stage2_size);
		fclose(fp);
		return -1;
	}

	fseek(fp, BOOT_HEADER_SIZE + stage1_size, SEEK_SET);

	if (fread(stage2, stage2_size, 1, fp) != 1) {
		printf("Read stage2 error!\n");
		free(stage2);
		fclose(fp);
		return -1;
	}

	checksum = 0;
	for (i = 0; i < stage2_size; i++)
		checksum += stage2[i];

	// change to big endian
	pheader->stage2_size     = cpu_to_be32(stage2_size);
	pheader->stage2_checksum = cpu_to_be32(checksum);

	rewind(fp);

	if (fwrite(header, BOOT_HEADER_SIZE, 1, fp) != 1) {
		printf("Wirte boot header error!\n");
		free(stage2);
		fclose(fp);
		return -1;
	}

	free(stage2);
	fclose(fp);
	return 0;
}

int main(int argc, char *argv[])
{
	int cmd;

	if (argc < 3) {
		printf("param error!\n");
		return -1;
	}

	cmd = strtoul(argv[2], NULL, 0);
	switch (cmd) {
		case CMD_MODIFY_STAGE2:
			if (argv[3])
				modify_stage2(argv[1], strtoul(argv[3], NULL, 0));
			else
				modify_stage2(argv[1], 0);
			break;
		default:
			break;
	}

	return 0;
}
