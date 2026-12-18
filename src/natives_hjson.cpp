#include <cstring>
#include <cstdio>

#include "smsdk_ext.h"
#include "extension.h"
#include "data_handle.h"
#include "hjson_parse.h"
#include "natives.h"

// The last parse failure on the game thread (natives run there only).
static HjsonError g_last_error;
static bool g_has_error = false;

static DataNode* ParseKeepingError(const char* data, size_t len) {
    HjsonError err;
    DataNode* parsed = HjsonParse(data, len, &err);
    g_has_error = parsed == nullptr;
    if (g_has_error) g_last_error = err;
    return parsed;
}

static void SetFileError(const char* msg) {
    g_has_error = true;
    g_last_error = HjsonError();
    g_last_error.message = msg;
}

// async2_HjsonParseString(const char[] str) -> Json
static cell_t Native_HjsonParseString(IPluginContext* pContext, const cell_t* params) {
    char* str;
    pContext->LocalToString(params[1], &str);

    DataNode* parsed = ParseKeepingError(str, strlen(str));
    if (!parsed)
        return 0;

    DataHandle* handle = new DataHandle(parsed);
    int id = g_handle_manager.CreateHandle(static_cast<void*>(handle), HANDLE_JSON_VALUE, pContext);
    if (id == 0) {
        delete handle;
        return 0;
    }
    return id;
}

// async2_HjsonParseFile(const char[] path) -> Json
static cell_t Native_HjsonParseFile(IPluginContext* pContext, const cell_t* params) {
    char* path;
    pContext->LocalToString(params[1], &path);

    char fullpath[PLATFORM_MAX_PATH];
    smutils->BuildPath(Path_Game, fullpath, sizeof(fullpath), "%s", path);

    FILE* f = fopen(fullpath, "rb");
    if (!f) {
        SetFileError("cannot open the file");
        return 0;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    if (size <= 0 || size > 64 * 1024 * 1024) { // 64 MB limit
        fclose(f);
        SetFileError(size <= 0 ? "the file is empty" : "the file is over 64 MB");
        return 0;
    }
    fseek(f, 0, SEEK_SET);

    char* buf = new char[size];
    size_t read = fread(buf, 1, size, f);
    fclose(f);

    if (static_cast<long>(read) != size) {
        delete[] buf;
        SetFileError("cannot read the file");
        return 0;
    }

    DataNode* parsed = ParseKeepingError(buf, read);
    delete[] buf;

    if (!parsed)
        return 0;

    DataHandle* handle = new DataHandle(parsed);
    int id = g_handle_manager.CreateHandle(static_cast<void*>(handle), HANDLE_JSON_VALUE, pContext);
    if (id == 0) {
        delete handle;
        return 0;
    }
    return id;
}

// async2_HjsonGetLastError(char[] buffer, int maxlen, int &line = 0, int &column = 0) -> bool
static cell_t Native_HjsonGetLastError(IPluginContext* pContext, const cell_t* params) {
    cell_t* line;
    cell_t* column;
    pContext->LocalToPhysAddr(params[3], &line);
    pContext->LocalToPhysAddr(params[4], &column);
    if (!g_has_error) {
        pContext->StringToLocal(params[1], params[2], "");
        *line = 0;
        *column = 0;
        return 0;
    }
    pContext->StringToLocalUTF8(params[1], params[2], g_last_error.message.c_str(), nullptr);
    *line = g_last_error.line;
    *column = g_last_error.column;
    return 1;
}

sp_nativeinfo_t g_HjsonNatives[] = {
    {"async2_HjsonParseString", Native_HjsonParseString},
    {"async2_HjsonParseFile",   Native_HjsonParseFile},
    {"async2_HjsonGetLastError", Native_HjsonGetLastError},
    {nullptr,                   nullptr},
};
