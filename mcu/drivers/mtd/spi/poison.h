#ifndef _POISON_H
#define _POISON_H

/*
 * used to verify that nobody uses non-initialized list entries.
 */
#define LIST_POISON1  ((void *) 0x0)
#define LIST_POISON2  ((void *) 0x0)

#endif
