/**
 * textcombine.c - Shell context menu exe
 *
 * Reads the full selection from the active Explorer window using
 * IShellWindows -> IShellBrowser -> IFolderView -> IShellItemArray.
 * No file count limits.
 *
 * Registered as a simple shell verb under HKCR\*\shell with Extended flag
 * for Shift+Right-Click only.
 */

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#define COBJMACROS
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <exdisp.h>
#include <shlwapi.h>
#include <strsafe.h>
#include <stdlib.h>

#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")
#pragma comment(lib, "shlwapi.lib")
#define MAX_FILE_READ (64 * 1024 * 1024)
#define BINARY_CHECK  8192

/* ======================================================================== */
/* Binary detection                                                         */
/* ======================================================================== */

static BOOL IsBinaryData(const BYTE *p, DWORD size)
{
    DWORD i, nulls = 0, ctrl = 0;
    DWORD check = (size < BINARY_CHECK) ? size : BINARY_CHECK;
    if (check == 0) return FALSE;
    if (size >= 3 && p[0]==0xEF && p[1]==0xBB && p[2]==0xBF) return FALSE;
    if (size >= 2 && p[0]==0xFF && p[1]==0xFE) return FALSE;
    if (size >= 2 && p[0]==0xFE && p[1]==0xFF) return FALSE;
    for (i = 0; i < check; i++) {
        if (p[i] == 0x00) nulls++;
        else if (p[i] < 0x09 || (p[i] > 0x0D && p[i] < 0x20 && p[i] != 0x1B)) ctrl++;
    }
    if (nulls > 0) return TRUE;
    if (ctrl * 10 > check) return TRUE;
    return FALSE;
}

/* ======================================================================== */
/* File helpers                                                             */
/* ======================================================================== */

static BYTE *ReadFileContents(LPCWSTR path, DWORD *pSize)
{
    HANDLE h; DWORD sz, rd; BYTE *buf;
    *pSize = 0;
    h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return NULL;
    sz = GetFileSize(h, NULL);
    if (sz == INVALID_FILE_SIZE || sz > MAX_FILE_READ) { CloseHandle(h); return NULL; }
    buf = (BYTE *)malloc(sz + 1);
    if (!buf) { CloseHandle(h); return NULL; }
    if (!ReadFile(h, buf, sz, &rd, NULL)) { free(buf); CloseHandle(h); return NULL; }
    CloseHandle(h);
    buf[rd] = 0; *pSize = rd;
    return buf;
}
static LPCWSTR GetFileName(LPCWSTR path)
{
    LPCWSTR s = wcsrchr(path, L'\\');
    LPCWSTR f = wcsrchr(path, L'/');
    if (f && (!s || f > s)) s = f;
    return s ? s + 1 : path;
}

static void GetDirectoryPart(LPCWSTR path, LPWSTR dir, DWORD cch)
{
    LPCWSTR name = GetFileName(path);
    size_t len = name - path;
    if (len == 0) { StringCchCopyW(dir, cch, L".\\"); return; }
    if (len >= cch) len = cch - 1;
    memcpy(dir, path, len * sizeof(WCHAR));
    dir[len] = L'\0';
}
/* ======================================================================== */
/* Combine operation                                                        */
/* ======================================================================== */

static void DoCombine(LPWSTR *paths, int count)
{
    WCHAR szOut[MAX_PATH], szDir[MAX_PATH], szMsg[1024];
    HANDLE hOut;
    int i, written = 0, skipped = 0;
    DWORD dw;

    if (count == 0) return;
    GetDirectoryPart(paths[0], szDir, MAX_PATH);
    StringCchPrintfW(szOut, MAX_PATH, L"%sCOMBINED %s.txt",
                     szDir, GetFileName(paths[0]));

    hOut = CreateFileW(szOut, GENERIC_WRITE, 0, NULL,
                       CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hOut == INVALID_HANDLE_VALUE) {
        StringCchPrintfW(szMsg, 1024, L"Failed to create:\n\n%s\n\nError: %lu",
                         szOut, GetLastError());
        MessageBoxW(NULL, szMsg, L"Text Combiner", MB_OK | MB_ICONERROR);
        return;
    }

    { BYTE bom[] = {0xEF,0xBB,0xBF}; WriteFile(hOut, bom, 3, &dw, NULL); }
    for (i = 0; i < count; i++) {
        BYTE *data; DWORD size;
        LPCWSTR name = GetFileName(paths[i]);
        data = ReadFileContents(paths[i], &size);
        if (!data) { skipped++; continue; }
        if (IsBinaryData(data, size)) { free(data); skipped++; continue; }
        {
            char hdr[MAX_PATH + 64], nameU8[MAX_PATH];
            WideCharToMultiByte(CP_UTF8, 0, name, -1, nameU8, MAX_PATH, NULL, NULL);
            if (written > 0) WriteFile(hOut, "\r\n", 2, &dw, NULL);
            StringCchPrintfA(hdr, sizeof(hdr),
                "================ %s ================\r\n", nameU8);
            WriteFile(hOut, hdr, (DWORD)lstrlenA(hdr), &dw, NULL);
        }
        if (size >= 3 && data[0]==0xEF && data[1]==0xBB && data[2]==0xBF)
            WriteFile(hOut, data + 3, size - 3, &dw, NULL);
        else
            WriteFile(hOut, data, size, &dw, NULL);
        if (size > 0 && data[size-1] != '\n')
            WriteFile(hOut, "\r\n", 2, &dw, NULL);
        free(data);
        written++;
    }
    CloseHandle(hOut);

    if (written == 0) {
        DeleteFileW(szOut);
        MessageBoxW(NULL, L"None of the selected files contained readable text.",
                    L"Text Combiner", MB_OK | MB_ICONWARNING);
    } else {
        StringCchPrintfW(szMsg, 1024, L"Combined %d file(s) into:\n\n%s", written, szOut);
        if (skipped > 0) {
            WCHAR extra[128];
            StringCchPrintfW(extra, 128, L"\n\n(%d skipped - binary or unreadable)", skipped);
            StringCchCatW(szMsg, 1024, extra);
        }
        MessageBoxW(NULL, szMsg, L"Text Combiner", MB_OK | MB_ICONINFORMATION);
    }
}
/* ======================================================================== */
/* Get selected files from the foreground Explorer window                   */
/* Uses IShellWindows -> IWebBrowserApp -> IServiceProvider ->              */
/*      IShellBrowser -> IShellView -> IFolderView2 -> GetSelection         */
/* ======================================================================== */

static int GetExplorerSelection(LPWSTR **ppPaths)
{
    IShellWindows *psw = NULL;
    IDispatch *pdisp = NULL;
    IWebBrowserApp *pwba = NULL;
    IServiceProvider *psp = NULL;
    IShellBrowser *psb = NULL;
    IShellView *psv = NULL;
    IFolderView2 *pfv2 = NULL;
    IShellItemArray *psia = NULL;
    LONG count, i;
    VARIANT v;
    HWND hwndFg;
    int fileCount = 0;
    LPWSTR *paths = NULL;

    *ppPaths = NULL;
    hwndFg = GetForegroundWindow();

    if (FAILED(CoCreateInstance(&CLSID_ShellWindows, NULL, CLSCTX_ALL,
                                &IID_IShellWindows, (void **)&psw)))
        return 0;

    IShellWindows_get_Count(psw, &count);
    for (i = 0; i < count; i++) {
        HWND hwndWBA = NULL;
        DWORD dwCount = 0;
        DWORD j;

        VariantInit(&v);
        V_VT(&v) = VT_I4;
        V_I4(&v) = i;

        if (FAILED(IShellWindows_Item(psw, v, &pdisp)) || !pdisp)
            continue;

        if (FAILED(IDispatch_QueryInterface(pdisp, &IID_IWebBrowserApp, (void **)&pwba))) {
            IDispatch_Release(pdisp); pdisp = NULL;
            continue;
        }
        IDispatch_Release(pdisp); pdisp = NULL;

        /* Check if this is the foreground Explorer window */
        IWebBrowserApp_get_HWND(pwba, (SHANDLE_PTR *)&hwndWBA);
        if ((HWND)(LONG_PTR)hwndWBA != hwndFg) {
            IWebBrowserApp_Release(pwba); pwba = NULL;
            continue;
        }
        /* Navigate: IWebBrowserApp -> IServiceProvider -> IShellBrowser -> IShellView -> IFolderView2 */
        if (FAILED(IWebBrowserApp_QueryInterface(pwba, &IID_IServiceProvider, (void **)&psp))) {
            IWebBrowserApp_Release(pwba); pwba = NULL;
            continue;
        }
        IWebBrowserApp_Release(pwba); pwba = NULL;

        if (FAILED(IServiceProvider_QueryService(psp, &SID_STopLevelBrowser,
                                                  &IID_IShellBrowser, (void **)&psb))) {
            IServiceProvider_Release(psp); psp = NULL;
            continue;
        }
        IServiceProvider_Release(psp); psp = NULL;

        if (FAILED(IShellBrowser_QueryActiveShellView(psb, &psv))) {
            IShellBrowser_Release(psb); psb = NULL;
            continue;
        }
        IShellBrowser_Release(psb); psb = NULL;

        if (FAILED(IShellView_QueryInterface(psv, &IID_IFolderView2, (void **)&pfv2))) {
            IShellView_Release(psv); psv = NULL;
            continue;
        }
        IShellView_Release(psv); psv = NULL;
        /* Get the selection as IShellItemArray */
        if (FAILED(IFolderView2_GetSelection(pfv2, FALSE, &psia))) {
            IFolderView2_Release(pfv2); pfv2 = NULL;
            continue;
        }
        IFolderView2_Release(pfv2); pfv2 = NULL;

        IShellItemArray_GetCount(psia, &dwCount);
        if (dwCount == 0) {
            IShellItemArray_Release(psia); psia = NULL;
            continue;
        }

        paths = (LPWSTR *)malloc(dwCount * sizeof(LPWSTR));
        if (!paths) {
            IShellItemArray_Release(psia); psia = NULL;
            break;
        }

        for (j = 0; j < dwCount; j++) {
            IShellItem *psi = NULL;
            LPWSTR pszPath = NULL;
            if (SUCCEEDED(IShellItemArray_GetItemAt(psia, j, &psi))) {
                if (SUCCEEDED(IShellItem_GetDisplayName(psi, SIGDN_FILESYSPATH, &pszPath))) {
                    size_t len = wcslen(pszPath) + 1;
                    paths[fileCount] = (LPWSTR)malloc(len * sizeof(WCHAR));
                    if (paths[fileCount]) {
                        memcpy(paths[fileCount], pszPath, len * sizeof(WCHAR));
                        fileCount++;
                    }
                    CoTaskMemFree(pszPath);
                }
                IShellItem_Release(psi);
            }
        }
        IShellItemArray_Release(psia); psia = NULL;
        break;  /* Found the right window, done */
    }

    IShellWindows_Release(psw);
    *ppPaths = paths;
    return fileCount;
}
/* ======================================================================== */
/* Entry point                                                              */
/* ======================================================================== */

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR lpCmd, int nShow)
{
    LPWSTR *paths = NULL;
    int count, i;

    (void)hInst; (void)hPrev; (void)lpCmd; (void)nShow;

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    count = GetExplorerSelection(&paths);
    if (count == 0 || !paths) {
        MessageBoxW(NULL,
            L"Could not read the selected files from Explorer.\n\n"
            L"Make sure you right-click from within an Explorer window.",
            L"Text Combiner", MB_OK | MB_ICONWARNING);
        CoUninitialize();
        return 1;
    }

    DoCombine(paths, count);

    for (i = 0; i < count; i++)
        free(paths[i]);
    free(paths);

    CoUninitialize();
    return 0;
}