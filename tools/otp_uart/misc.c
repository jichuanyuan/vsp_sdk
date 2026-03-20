#include "misc.h"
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

uint32_t be32_to_cpu(uint32_t v)
{
    if (is_little_endian())
        return switch_endian(v);
    else
        return v;
}

uint32_t cpu_to_be32(uint32_t v)
{
    if (is_little_endian())
        return switch_endian(v);
    else
        return v;
}

uint32_t le32_to_cpu(uint32_t v)
{
    if (is_little_endian())
        return v;
    else
        return switch_endian(v);
}

uint32_t cpu_to_le32(uint32_t v)
{
    if (is_little_endian())
        return v;
    else
        return switch_endian(v);
}

unsigned int CRC32Common(unsigned char* pBuffer, unsigned int nSize)
{
	return crc32(0, pBuffer, nSize);
}
