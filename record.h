#ifndef RECORD_H
#define RECORD_H

#include <stdbool.h>
#include <wchar.h>
#include <windows.h>

bool record_default_path(wchar_t path[MAX_PATH]);
int record_load(const wchar_t *path);
bool record_save(const wchar_t *path, int score);
bool record_writer_start(const wchar_t *path);
bool record_writer_submit(int score);
bool record_writer_stop(DWORD timeout_ms);

#endif
