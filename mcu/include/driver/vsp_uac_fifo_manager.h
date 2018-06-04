#ifndef AUD_BUFF_MNGR_H
#define AUD_BUFF_MNGR_H

#include <types.h>
#include <autoconf.h>

#ifdef CONFIG_VSP_UAC_WORKS_ON_SRAM
#define AIN_BUFFER_NUM CONFIG_VSP_SRAM_CONTEXT_NUM
#endif

#if defined(CONFIG_VSP_UAC_WORKS_ON_DDR) || defined(CONFIG_VSP_UAC_WORKS_ON_LINUX)
#define AIN_BUFFER_NUM CONFIG_VSP_DDR_CONTEXT_NUM
#endif

typedef int (*RD_CALLBACK)(unsigned int rd_addr,unsigned int size);

unsigned int AudioBuffMngrInit(void *aud_buff,unsigned int aud_buff_size,bool aout,unsigned int call_interval);

void AudioBuffMngrDone(unsigned int handle);

void * AudioBuffProduce(unsigned int handle,void *buff,unsigned int size);

void * AudioBuffConsume(unsigned int handle,unsigned int size);
int AudioBuffConsumerRegister(unsigned int handle,RD_CALLBACK aud_consumer);
void AudioBuffConsumeStart(unsigned int handle);

#endif
