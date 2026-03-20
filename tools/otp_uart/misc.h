#ifndef __MISC_H_
#define __MISC_H_

typedef unsigned int uint32_t;
typedef unsigned char uint8_t;
typedef int int32_t;

uint32_t be32_to_cpu(uint32_t v);
uint32_t cpu_to_be32(uint32_t v);
uint32_t le32_to_cpu(uint32_t v);
uint32_t cpu_to_le32(uint32_t v);

uint32_t crc32 (uint32_t crc, const unsigned char/*Bytef*/ *p, unsigned int/*uInt*/ len);
unsigned int CRC32Common(unsigned char* pBuffer, unsigned int nSize);

#endif