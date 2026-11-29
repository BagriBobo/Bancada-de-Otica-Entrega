#include "record.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool record_default_path(wchar_t path[MAX_PATH])
{
    wchar_t app_data[MAX_PATH];
    wchar_t folder[MAX_PATH];
    DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", app_data, MAX_PATH);

    if (length == 0 || length >= MAX_PATH) return false;
    if (swprintf_s(folder, MAX_PATH, L"%ls\\BancadaDeOtica", app_data) < 0) return false;
    if (!CreateDirectoryW(folder, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return false;
    return swprintf_s(path, MAX_PATH, L"%ls\\recorde.txt", folder) > 0;
}

int record_load(const wchar_t *path)
{
    FILE *file;
    char buffer[32];
    char *end;
    long value;
    bool valid;
    size_t length;

    if (_wfopen_s(&file, path, L"rb") != 0) return 0;
    length = fread(buffer, 1, sizeof buffer - 1, file);
    valid = feof(file) && !ferror(file) && memchr(buffer, '\0', length) == NULL;
    fclose(file);
    if (!valid) return 0;

    buffer[length] = '\0';
    errno = 0;
    value = strtol(buffer, &end, 10);
    valid = end != buffer && errno != ERANGE && value >= 0 && value <= INT_MAX;
    while (isspace((unsigned char)*end)) ++end;
    valid = valid && *end == '\0';
    return valid ? (int)value : 0;
}

static bool write_record(const wchar_t *path, int score)
{
    wchar_t folder[MAX_PATH];
    wchar_t temporary[MAX_PATH];
    wchar_t *separator;
    FILE *file;
    bool written;

    if (wcscpy_s(folder, MAX_PATH, path) != 0) return false;
    separator = wcsrchr(folder, L'\\');
    if (!separator) return false;
    separator[1] = L'\0';
    if (GetTempFileNameW(folder, L"bdo", 0, temporary) == 0) return false;

    /* Grava ao lado do recorde e substitui o arquivo somente apos fechar com sucesso. */
    written = false;
    if (_wfopen_s(&file, temporary, L"w") == 0) {
        written = fprintf(file, "%d\n", score) > 0;
        if (fclose(file) != 0) written = false;
    }
    if (written && MoveFileExW(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return true;
    }

    DeleteFileW(temporary);
    return false;
}

bool record_save(const wchar_t *path, int score)
{
    HANDLE lock;
    DWORD wait;
    bool saved = false;

    if (score < 0) return false;
    lock = CreateMutexW(NULL, FALSE, L"Local\\BancadaDeOticaRecord");
    if (!lock) return false;
    wait = WaitForSingleObject(lock, 1000);
    if (wait == WAIT_OBJECT_0 || wait == WAIT_ABANDONED) {
        /* Duas instancias abertas ainda devem preservar o maior valor salvo. */
        saved = record_load(path) >= score || write_record(path, score);
        ReleaseMutex(lock);
    }
    CloseHandle(lock);
    return saved;
}

static SRWLOCK writer_guard = SRWLOCK_INIT;
static HANDLE writer_thread;
static HANDLE writer_request;
static HANDLE writer_stop_event;
static wchar_t writer_path[MAX_PATH];
static int writer_pending_score;
static int writer_saved_score;

static DWORD WINAPI record_writer_main(void *unused)
{
    HANDLE events[] = {writer_stop_event, writer_request};
    DWORD retry_delay = 100;
    bool retrying = false;
    bool stopping = false;
    (void)unused;

    for (;;) {
        int score;
        int saved_score;
        wchar_t path[MAX_PATH];
        DWORD wait;

        AcquireSRWLockShared(&writer_guard);
        score = writer_pending_score;
        saved_score = writer_saved_score;
        wcscpy_s(path, MAX_PATH, writer_path);
        ReleaseSRWLockShared(&writer_guard);

        if (score <= saved_score) {
            wait = WaitForMultipleObjects(2, events, FALSE, INFINITE);
            if (wait == WAIT_OBJECT_0) stopping = true;
            else if (wait != WAIT_OBJECT_0 + 1) {
                fprintf(stderr, "Falha aguardando a fila de recorde.\n");
                break;
            }
            if (stopping) break;
            continue;
        }

        if (record_save(path, score)) {
            AcquireSRWLockExclusive(&writer_guard);
            if (writer_saved_score < score) writer_saved_score = score;
            ReleaseSRWLockExclusive(&writer_guard);
            if (retrying) fprintf(stderr, "Recorde salvo apos nova tentativa.\n");
            retrying = false;
            retry_delay = 100;
        } else if (!retrying) {
            fprintf(stderr, "Falha temporaria ao salvar o recorde; novas tentativas agendadas.\n");
            retrying = true;
        }

        if (WaitForSingleObject(writer_stop_event, 0) == WAIT_OBJECT_0) stopping = true;
        if (stopping) break;
        if (retrying) {
            wait = WaitForMultipleObjects(2, events, FALSE, retry_delay);
            if (wait == WAIT_OBJECT_0) stopping = true;
            else if (wait == WAIT_FAILED) {
                fprintf(stderr, "Falha aguardando nova tentativa do recorde.\n");
                break;
            }
            if (retry_delay < 5000) retry_delay = retry_delay > 2500 ? 5000 : retry_delay * 2;
        }
    }
    return 0;
}

bool record_writer_start(const wchar_t *path)
{
    HANDLE request;
    HANDLE stop_event;
    HANDLE thread;

    if (!path || !*path) return false;
    AcquireSRWLockExclusive(&writer_guard);
    if (writer_thread) {
        ReleaseSRWLockExclusive(&writer_guard);
        return true;
    }
    request = CreateEventW(NULL, FALSE, FALSE, NULL);
    stop_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (!request || !stop_event || wcscpy_s(writer_path, MAX_PATH, path) != 0) {
        if (request) CloseHandle(request);
        if (stop_event) CloseHandle(stop_event);
        ReleaseSRWLockExclusive(&writer_guard);
        return false;
    }
    writer_request = request;
    writer_stop_event = stop_event;
    writer_saved_score = record_load(path);
    writer_pending_score = writer_saved_score;
    thread = CreateThread(NULL, 0, record_writer_main, NULL, 0, NULL);
    if (!thread) {
        writer_request = NULL;
        writer_stop_event = NULL;
        writer_path[0] = L'\0';
        CloseHandle(request);
        CloseHandle(stop_event);
        ReleaseSRWLockExclusive(&writer_guard);
        return false;
    }
    writer_thread = thread;
    ReleaseSRWLockExclusive(&writer_guard);
    return true;
}

bool record_writer_submit(int score)
{
    bool submitted;

    if (score < 0) return false;
    AcquireSRWLockExclusive(&writer_guard);
    if (!writer_thread || WaitForSingleObject(writer_stop_event, 0) == WAIT_OBJECT_0) {
        ReleaseSRWLockExclusive(&writer_guard);
        return false;
    }
    if (score > writer_pending_score) writer_pending_score = score;
    submitted = SetEvent(writer_request) != 0;
    ReleaseSRWLockExclusive(&writer_guard);
    return submitted;
}

bool record_writer_stop(DWORD timeout_ms)
{
    HANDLE thread;
    DWORD wait;
    bool saved;

    AcquireSRWLockExclusive(&writer_guard);
    thread = writer_thread;
    if (!thread) {
        ReleaseSRWLockExclusive(&writer_guard);
        return true;
    }
    SetEvent(writer_stop_event);
    ReleaseSRWLockExclusive(&writer_guard);

    wait = WaitForSingleObject(thread, timeout_ms);
    if (wait != WAIT_OBJECT_0) return false;

    AcquireSRWLockExclusive(&writer_guard);
    saved = writer_saved_score >= writer_pending_score;
    CloseHandle(writer_thread);
    CloseHandle(writer_request);
    CloseHandle(writer_stop_event);
    writer_thread = NULL;
    writer_request = NULL;
    writer_stop_event = NULL;
    writer_path[0] = L'\0';
    ReleaseSRWLockExclusive(&writer_guard);
    return saved;
}
