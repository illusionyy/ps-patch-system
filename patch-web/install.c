// based on https://github.com/ps5-payload-dev/websrv/commit/f2e030daadcccc42caa326505a0cdc92de10ef13
// adjust to hardcode titleid, and path by macro

#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include <ps5/kernel.h>

#include <sys/stat.h>
#include <stdint.h>
#include <errno.h>
#include <stddef.h>

#include "../shared/server_data.h"
#include "../shared/macro.h"
#include "../shared/file.h"

#include <generated/icon0_png.inc.h>
#include <generated/icon0_patch_png.inc.h>
#include <generated/pic1_png.inc.h>
#include <generated/pic0_dds.inc.h>

// must be in this order
#pragma comment(lib, "SceIpmi")
#pragma comment(lib, "SceAppInstUtil")

extern int sceAppInstUtilInitialize(void);
extern int sceAppInstUtilAppInstallAll(void*);
extern int sceAppInstUtilAppUnInstall(const char*);

static int install_app(const char* title_id, const char* dir)
{
    int (*sceAppInstUtilAppInstallTitleDir)(const char*, const char*, void*) = 0;
    uint32_t handle = 0;

    if (!kernel_dynlib_handle(-1, "libSceAppInstUtil.sprx", &handle))
    {
        static const char nid[] = "Wudg3Xe3heE";
        sceAppInstUtilAppInstallTitleDir = (void*)kernel_dynlib_resolve(-1, handle, nid);
    }

    if (sceAppInstUtilAppInstallTitleDir)
    {
        return sceAppInstUtilAppInstallTitleDir(title_id, dir, 0);
    }
    return sceAppInstUtilAppInstallAll(0);
}

static int install_file(const char* path, const void* data, const size_t size)
{
    return write_file(path, data, size);
}

typedef struct img_data
{
    const void* m_icon0;
    const size_t m_icon0_len;
    const void* m_pic0;
    const size_t m_pic0_len;
    const void* m_dds;
    const size_t m_dds_len;
} img_data;

// 1 if the installed sce_sys file is identical to the embedded one
static int file_matches(const char* title_id, const char* name, const void* data, const size_t size)
{
    char path[MAX_PATH + 1] = {};
    char buf[4096];
    size_t pos = 0;
    size_t n = 0;
    snprintf_clear(path, _countof_1(path), "/user/app/%s/sce_sys/%s", title_id, name);
    FILE* fp = fopen(path, "rb");
    if (!fp)
    {
        return 0;
    }
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0)
    {
        if (n > size - pos || memcmp(buf, (const char*)data + pos, n))
        {
            break;
        }
        pos += n;
    }
    fclose(fp);
    return !n && pos == size;
}

static int install_shortcut(const char* title_id, const char* url, const char* friendly_name, const img_data* pImg)
{
    struct d
    {
        char path[MAX_PATH + 1];
        char json[1024 + 1];
        struct stat st;
    } d = {};

    snprintf_clear(d.path, _countof_1(d.path), "/user/appmeta/%s/param.json", title_id);
    int installed = !stat(d.path, &d.st);
    snprintf_clear(d.path, _countof_1(d.path), "/user/app/%s/param.json", title_id);
    installed |= !stat(d.path, &d.st);

    const int icon_ok = file_matches(title_id, "icon0.png", pImg->m_icon0, pImg->m_icon0_len);
    const int background_ok = file_matches(title_id, "pic0.dds", pImg->m_dds, pImg->m_dds_len);

    // nothing to do: don't even start the install service
    if (installed && icon_ok && background_ok)
    {
        return 0;
    }

    if (sceAppInstUtilInitialize())
    {
        return 0;
    }

    if (installed)
    {
        // outdated art: the PS5 only reads it at registration, so register again
        if (sceAppInstUtilAppUnInstall(title_id))
        {
            return -1;
        }
        sleep(3);
    }

    // a folder left over from an earlier install is fine
    snprintf_clear(d.path, _countof_1(d.path), "/user/app/%s", title_id);
    if (mkdir(d.path, 0755) && errno != EEXIST)
    {
        perror("mkdir");
        return -1;
    }

    snprintf_clear(d.path, _countof_1(d.path), "/user/app/%s/sce_sys", title_id);
    if (mkdir(d.path, 0755) && errno != EEXIST)
    {
        perror("mkdir");
        return -1;
    }

    snprintf_clear(d.json, _countof_1(d.json),
                   "{\n"
                   "    \"titleId\": \"%s\",\n"
                   "    \"applicationCategoryType\": 65536,"
                   "    \"deeplinkUri\": \"%s\",\n"
                   "    \"localizedParameters\": {\n"
                   "        \"defaultLanguage\": \"en-US\",\n"
                   "        \"en-US\": {\n"
                   "            \"titleName\": \"%s\"\n"
                   "        }\n"
                   "    }\n"
                   "}\n",
                   title_id,
                   url,
                   friendly_name);
    snprintf_clear(d.path, _countof_1(d.path), "/user/app/%s/sce_sys/param.json", title_id);

    if (install_file(d.path, d.json, strlen(d.json)))
    {
        return -1;
    }
    if (pImg->m_icon0 && pImg->m_icon0_len)
    {
        snprintf_clear(d.path, _countof_1(d.path), "/user/app/%s/sce_sys/icon0.png", title_id);
        if (install_file(d.path, pImg->m_icon0, pImg->m_icon0_len))
        {
            return -1;
        }
    }
    if (pImg->m_pic0 && pImg->m_pic0_len)
    {
        // pic0 is the home screen background, pic1 the launch screen
        static const char* const names[] = {"pic0.png", "pic1.png"};
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        {
            snprintf_clear(d.path, _countof_1(d.path), "/user/app/%s/sce_sys/%s", title_id, names[i]);
            if (install_file(d.path, pImg->m_pic0, pImg->m_pic0_len))
            {
                return -1;
            }
        }
    }
    // the home screen reads its backgrounds from BC7 DDS, not PNG
    if (pImg->m_dds && pImg->m_dds_len)
    {
        static const char* const names[] = {"pic0.dds", "pic1.dds"};
        for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        {
            snprintf_clear(d.path, _countof_1(d.path), "/user/app/%s/sce_sys/%s", title_id, names[i]);
            if (install_file(d.path, pImg->m_dds, pImg->m_dds_len))
            {
                return -1;
            }
        }
    }
    return install_app(title_id, "/user/app/");
}

#if !defined(WEB_PORT)
#pragma error "WEB_PORT not defined"
#endif

int install_launcher(void)
{
    const img_data icon = {
        .m_icon0 = icon0_patch_png_data,
        .m_icon0_len = sizeof(icon0_patch_png_data),
        .m_pic0 = pic1_png_data,
        .m_pic0_len = sizeof(pic1_png_data),
        .m_dds = pic0_dds_data,
        .m_dds_len = sizeof(pic0_dds_data),
    };
    return install_shortcut("ILNY26228", "http://127.0.0.1:" xstr(WEB_PORT), "Patch Manager", &icon);
}
