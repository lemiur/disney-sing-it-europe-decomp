/* LOADFILE RPC client. Original eeloadfile.c. */
#include "loadfile.h"

static int _bind_check = -1;
static char *_lfwildcard = "....";
static _sceLoadFileData _senddata CACHE_ALIGNED;
static sceSifClientData cd CACHE_ALIGNED;
static char _lfversion[4];

/* Bind once and cache the four-byte server version. */
static int _lf_bind(void)
{
    int delay;
    if (_bind_check < 0) {
        for (;;) {
            if (sceSifBindRpc(&cd, LF_SERVER, 0) < 0)
                return -1;
            if (cd.serve) {
                _bind_check = 0;
                if (sceSifCallRpc(&cd, LF_VERSION, 0, 0, 0, &_senddata, sizeof(_lfversion), 0, 0) < 0)
                    return LF_RPC_ERROR;
                memcpy(_lfversion, &_senddata, sizeof(_lfversion));
                return 0;
            }
            for (delay = BIND_DELAY; delay--; )
                ;
        }
    }
    return 0;
}

/* Reject incompatible versions unless either library uses the wildcard. */
static int _lf_version(void)
{
    char *local = __ps2_klibinfo__ + LF_VERSION_OFFSET;
    int mismatch = 0;
    if (memcmp(_lfversion, local, sizeof(_lfversion)) &&
        memcmp(_lfversion, _lfwildcard, sizeof(_lfversion)) &&
        memcmp(local, _lfwildcard, sizeof(_lfversion)))
        mismatch = 1;
    return mismatch;
}

/* Force the next call to repeat binding and version negotiation. */
int sceSifLoadFileReset(void)
{
    _bind_check = -1;
    memset(_lfversion, 0, sizeof(_lfversion));
    return 0;
}

/* Start the module at an IOP address and return its ID and entry result. */
static int _sceSifLoadModuleBuffer(void *ptr, int args, const char *argp, int *result)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_BAD_VERSION;
    _senddata.code0 = (u_int)ptr;
    if (argp) {
        if (args > LF_LIMIT) {
            memcpy(_senddata.data1, argp, LF_LIMIT);
            _senddata.code1 = LF_LIMIT;
        } else {
            memcpy(_senddata.data1, argp, args);
            _senddata.code1 = args;
        }
    } else {
        _senddata.code1 = 0;
    }
    if (sceSifCallRpc(&cd, LF_BUFFER, 0, &_senddata, sizeof(_senddata), &_senddata, LF_MODULE_REPLY, 0, 0) < 0)
        return LF_RPC_ERROR;
    {
        int ret = _senddata.code0;
        *result = _senddata.code1;
        return ret;
    }
}

/* Invoke a module's stop entry with an optional argument block. */
int sceSifStopModule(int id, int args, const char *argp, int *result)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_BAD_VERSION;
    _senddata.code0 = id;
    if (argp) {
        if (args > LF_LIMIT) {
            memcpy(_senddata.data1, argp, LF_LIMIT);
            _senddata.code1 = LF_LIMIT;
        } else {
            memcpy(_senddata.data1, argp, args);
            _senddata.code1 = args;
        }
    } else {
        _senddata.code1 = 0;
    }
    if (sceSifCallRpc(&cd, LF_STOP, 0, &_senddata, sizeof(_senddata), &_senddata, LF_MODULE_REPLY, 0, 0) < 0)
        return LF_RPC_ERROR;
    {
        int ret = _senddata.code0;
        *result = _senddata.code1;
        return ret;
    }
}

/* Unload a module by ID. */
int sceSifUnloadModule(int id)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_BAD_VERSION;
    _senddata.code0 = id;
    if (sceSifCallRpc(&cd, LF_UNLOAD, 0, &_senddata, sizeof(id), &_senddata, sizeof(id), 0, 0) < 0)
        return LF_RPC_ERROR;
    return _senddata.code0;
}

/* Look up the ID of a named module. */
int sceSifSearchModuleByName(const char *name)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_BAD_VERSION;
    strncpy(_senddata.data0, name, LF_LIMIT);
    _senddata.data0[LF_LIMIT - 1] = 0;
    if (sceSifCallRpc(&cd, LF_SEARCH_NAME, 0, &_senddata, sizeof(_senddata), &_senddata, sizeof(int), 0, 0) < 0)
        return LF_RPC_ERROR;
    return _senddata.code0;
}

/* Find the module containing the given IOP address. */
int sceSifSearchModuleByAddress(void *addr)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_BAD_VERSION;
    _senddata.code0 = (u_int)addr;
    if (sceSifCallRpc(&cd, LF_SEARCH_ADDR, 0, &_senddata, sizeof(addr), &_senddata, sizeof(int), 0, 0) < 0)
        return LF_RPC_ERROR;
    return _senddata.code0;
}

/* Load from a buffer, discarding the entry result. */
int sceSifLoadModuleBuffer(void *ptr, int args, const char *argp)
{
    int result;
    return _sceSifLoadModuleBuffer(ptr, args, argp, &result);
}

/* Load from a buffer and pass back the entry result. */
int sceSifLoadStartModuleBuffer(void *ptr, int args, const char *argp, int *result)
{
    return _sceSifLoadModuleBuffer(ptr, args, argp, result);
}

/* Pack a module path and optional binary argument block for LOADFILE. */
static int _sceSifLoadModule(const char *name, int args, const char *argp, int *result, u_int command)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_BAD_VERSION;
    strncpy(_senddata.data0, name, LF_LIMIT);
    _senddata.data0[LF_LIMIT - 1] = 0;
    if (argp) {
        if (args > LF_LIMIT) {
            memcpy(_senddata.data1, argp, LF_LIMIT);
            _senddata.code0 = LF_LIMIT;
        } else {
            memcpy(_senddata.data1, argp, args);
            _senddata.code0 = args;
        }
    } else {
        _senddata.data1[0] = 0;
        _senddata.code0 = 0;
    }
    if (sceSifCallRpc(&cd, command, 0, &_senddata, sizeof(_senddata), &_senddata, LF_MODULE_REPLY, 0, 0) < 0)
        return LF_RPC_ERROR;
    {
        int ret = _senddata.code0;
        *result = _senddata.code1;
        return ret;
    }
}

/* Load a module by path. */
int sceSifLoadModule(const char *name, int args, const char *argp)
{
    int result;
    return _sceSifLoadModule(name, args, argp, &result, LF_MODULE);
}

/* Load a module by path and return its entry result separately. */
int sceSifLoadStartModule(const char *name, int args, const char *argp, int *result)
{
    return _sceSifLoadModule(name, args, argp, result, LF_MODULE);
}

/* Load the selected ELF section and extract the entry point and gp. */
static int _sceSifLoadElfPart(const char *name, const char *section, sceExecData *exec, u_int command)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (_lf_version())
        return LF_BAD_VERSION;
    strncpy(_senddata.data0, name, LF_LIMIT);
    _senddata.data0[LF_LIMIT - 1] = 0;
    strncpy(_senddata.data1, section, LF_LIMIT);
    _senddata.data1[LF_LIMIT - 1] = 0;
    if (sceSifCallRpc(&cd, command, 0, &_senddata, sizeof(_senddata), &_senddata, LF_ELF_REPLY, 0, 0) < 0)
        return LF_RPC_ERROR;
    if (!_senddata.code0)
        return LF_NO_ENTRY;
    exec->epc = _senddata.code0;
    exec->gp = _senddata.code1;
    return 0;
}

/* Load a named section. */
int sceSifLoadElfPart(const char *name, const char *section, sceExecData *exec)
{
    return _sceSifLoadElfPart(name, section, exec, LF_ELF);
}

/* Load all sections. */
int sceSifLoadElf(const char *name, sceExecData *exec)
{
    return _sceSifLoadElfPart(name, "all", exec, LF_ELF);
}

/* Both directions transfer one scalar. Reject invalid widths in the caller. */
#define COPY_IOP_VALUE(dst, src, width) { \
    if ((width) == LF_BYTE) \
        *(u_char *)(dst) = *(const u_char *)(src); \
    else if ((width) == LF_HALF) \
        *(u_short *)(dst) = *(const u_short *)(src); \
    else if ((width) == LF_WORD) \
        *(u_int *)(dst) = *(const u_int *)(src); \
    else \
        return LF_BAD_TYPE; \
}

/* Read a byte, halfword or word through the LOADFILE service. */
int sceSifGetIopAddr(void *addr, void *data, u_int type)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    if (type > LF_WORD)
        return LF_BAD_TYPE;
    _senddata.code0 = (u_int)addr;
    _senddata.code1 = type;
    if (sceSifCallRpc(&cd, LF_GET, 0, &_senddata, LF_IO_SIZE, &_senddata, LF_IO_SIZE, 0, 0) < 0)
        return LF_RPC_ERROR;
    COPY_IOP_VALUE(data, &_senddata.code0, type);
    return 0;
}

/* Write one value of the selected width through LOADFILE. */
int sceSifSetIopAddr(void *addr, const void *data, u_int type)
{
    if (_lf_bind() < 0)
        return LF_BIND_ERROR;
    _senddata.code0 = (u_int)addr;
    _senddata.code1 = type;
    COPY_IOP_VALUE(_senddata.data0, data, type);
    if (sceSifCallRpc(&cd, LF_SET, 0, &_senddata, LF_IO_SIZE, &_senddata, LF_ELF_REPLY, 0, 0) < 0)
        return LF_RPC_ERROR;
    return 0;
}
