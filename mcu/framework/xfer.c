#include <string.h>
#include <common.h>
#include <framework/xfer.h>

struct xfer_config {
    enum xfer_medium medium;
    int              flags;

    struct xfer_ops *ops;
    unsigned char    registered; // 1 : registered, 0 : not register

    unsigned char    used;       // 1 : in use, 0 : usable
};

static struct xfer_config xfer_configs[XFER_MEDIUM_MAX];

static int is_valid_xfer_medium(enum xfer_medium medium)
{
    if (medium >= XFER_MEDIUM_MAX)
        return 0;

    return 1;
}

static int is_support_xfer_medium(enum xfer_medium medium)
{
    return xfer_configs[medium].registered;
}

static int is_valid_fd(int fd)
{
    enum xfer_medium medium = fd;

    if (!is_valid_xfer_medium(medium))
        return 0;

    return 1;
}

int XferOperationRegsiter(enum xfer_medium medium, struct xfer_ops *op)
{
    if (!op) {
        printf ("%s, Invalid ops point(NULL)\n", __func__);
        return -1;
    }

    if (!is_valid_xfer_medium(medium)) {
        printf ("%s, Invalid xfer medium(%d)\n", __func__, medium);
        return -1;
    }

    if (xfer_configs[medium].registered) {
        printf ("%s, Register failed : already registered\n", __func__);
        return -1;
    }

    xfer_configs[medium].ops        = op;
    xfer_configs[medium].registered = 1;

    return 0;
}

int XferOperationUnregister(enum xfer_medium medium)
{
    if (!is_valid_xfer_medium(medium)) {
        printf ("%s, Invalid xfer medium(%d)\n", __func__, medium);
        return -1;
    }

    if (!xfer_configs[medium].used) {
        xfer_configs[medium].registered = 0;
        xfer_configs[medium].ops        = NULL;
        return 0;
    } else {
        printf ("%s, Unregister failed: medium is in use\n", __func__);
        return -1;
    }
}

int XferInit(void)
{
    unsigned int i;

    memset(xfer_configs, 0, sizeof(xfer_configs));

    for (i = 0; i < ARRAY_SIZE(xfer_configs); i++) {
        xfer_configs[i].medium = i;
        xfer_configs[i].flags  = XFER_FLAGS_DEFAULT;
    }

    return 0;
}

int XferDone(void)
{
    return 0;
}

int XferOpen(enum xfer_medium medium, int flags)
{
    int fd;

    if (!is_valid_xfer_medium(medium)) {
        printf ("%s, Invalid xfer type(%d)\n", __func__, medium);
        return -1;
    }

    if (!is_support_xfer_medium(medium)) {
        printf ("%s, Current xfer medium(%d) is not support\n", __func__, medium);
        return -1;
    }

    if (xfer_configs[medium].used) {
        fd = -1;
    } else {
        xfer_configs[medium].used = 1;
        xfer_configs[medium].flags  = flags;
        fd = medium;
    }

    return fd;
}

int XferClose(int fd)
{
    enum xfer_medium medium = fd;

    if (!is_valid_fd(fd)) {
        printf ("%s, Invalid fd(%d)\n", __func__, fd);
        return -1;
    }

    xfer_configs[medium].used = 0;

    return 0;
}

static int xfer_readwrite(int is_read, int fd, void *buf, unsigned int count)
{
    struct xfer_config *config;
    struct xfer_ops    *op;
    enum xfer_medium    medium = fd;

    if (!is_valid_fd(fd)) {
        printf ("%s, Invalid fd(%d)\n", __func__, fd);
        return -1;
    }

    if (!buf) {
        printf ("%s, Invalid buf(NULL)\n", __func__);
        return -1;
    }

    config = &xfer_configs[medium];
    op     = config->ops;

    if (!config->used) {
        printf ("%s, Outdated file descriptor\n", __func__);
        return -1;
    }

    // check flags
    if (is_read) {
        if (config->flags & XFER_FLAGS_NONLOCK)
            return (op->read_noblock == NULL) ? -1 : op->read_noblock(buf, count);
        else
            return (op->read == NULL) ? -1 : op->read(buf, count);
    } else {
        if (config->flags & XFER_FLAGS_NONLOCK)
            return (op->write_noblock == NULL) ? -1 : op->write_noblock(buf, count);
        else
            return (op->write == NULL) ? -1 : op->write(buf, count);
    }
}

int XferRead (int fd, void *buf, unsigned int count)
{
    return xfer_readwrite(1, fd, buf, count);
}

int XferWrite(int fd, void *buf, unsigned int count)
{
    return xfer_readwrite(0, fd, buf, count);
}
