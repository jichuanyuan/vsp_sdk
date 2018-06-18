/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_i2c.c: I2C Bridge
 *
 */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/i2c.h>
#include <linux/init.h>

#include "vsp_i2c.h"

static int virtual_i2c_xfer(struct i2c_adapter *adap,
                            struct i2c_msg *msgs, int num)
{
    static unsigned char value = 0x14;
    unsigned char reg;
    if(msgs[0].addr == 0x82)
    {
        if(msgs[0].flags == 0 && msgs[0].len == 2)//写操作
        {
            printk("write regs is 0x%x!\n",msgs[0].buf[0]);
            value = msgs[0].buf[1];
            printk("write value change is 0x%x!\n",value);
        }
        else if(msgs[0].flags == 0 && msgs[0].len == 1) //读操作前的写操作 设定寄存器地址
        {
            reg = msgs[0].buf[0];
            printk("write regs is 0x%x!\n",msgs[0].buf[0]);
        }
        else if(msgs[0].flags == I2C_M_RD)
        {
            msgs[0].buf[0] = value;
            printk("from reg read a value is 0x%x!\n",msgs[0].buf[0]);
        }
    }
    else
    {
        printk("------>device address error!\n");
    }

    printk("%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}


static unsigned int virtual_i2c_func(struct i2c_adapter *adap)
{
    printk("%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return I2C_FUNC_I2C;
}

static const struct i2c_algorithm virtual_i2c_algo = {
    .master_xfer   = virtual_i2c_xfer,
    .functionality = virtual_i2c_func,
};

static struct i2c_adapter virtual_i2c_adapter = {
    .name           = "virtual_i2c",
    .algo           = &virtual_i2c_algo,
    .owner          = THIS_MODULE,
};

int VspI2cInit(void)
{
    i2c_add_adapter(&virtual_i2c_adapter);
    printk("%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}

int VspI2cDone(void)
{
    i2c_del_adapter(&virtual_i2c_adapter);
    printk("%s:%d %s\n", __FILE__, __LINE__, __FUNCTION__);
    return 0;
}
