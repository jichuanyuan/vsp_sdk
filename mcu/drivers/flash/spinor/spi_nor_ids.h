/*****************************************
  Copyright (c) 2003-2022
  NationalChip Science & Technology Co., Ltd. All Rights Reserved
  Proprietary and Confidential
 *****************************************/

#ifndef __NORFLASH_LIST_H__
#define __NORFLASH_LIST_H__


#define FAST_READ             0X10
#define DUAL_READ             0X20
#define QUAD_READ             0X40

typedef struct {
	char               *name;
	int                jedec_id;
	unsigned int       size;
	unsigned int       flag;
} NORFLASH_INFO_T;

extern NORFLASH_INFO_T spinor_list[];

#endif //__NORFLASH_LIST_H__
