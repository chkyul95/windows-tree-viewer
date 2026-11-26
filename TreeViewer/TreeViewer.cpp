#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

void print_file(const wchar_t* name, int isDir, int indent) {
	if (indent) {
		printf("%*c", indent * 2, ' ');
	}
	if (isDir) {
		wprintf(L"\033[0;34m%ls\033[0m\n", name);
	} else {
		wprintf(L"%ls\n", name);
	}
}

int walk(const wchar_t* rawPath, int indent) {
	size_t raw_len = wcslen(rawPath);
	wchar_t* path = (wchar_t*)malloc((raw_len + 4) * sizeof(wchar_t));
	if (path == NULL) {
		return 1;
	}
	
	swprintf(path, raw_len + 4, L"%ls\\*", rawPath);

	WIN32_FIND_DATAW findData;
	HANDLE hFind = FindFirstFileW(path, &findData);

	if (hFind == INVALID_HANDLE_VALUE) {
		wprintf(L"FindFirstFileW failed: %ls (error code: %lu)\n", path, GetLastError());
		return 1;
	}

	do {
		const wchar_t* name = findData.cFileName;

		if (wcscmp(name, L".") == 0 || wcscmp(name, L"..") == 0) {
			continue;
		}

		if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
			print_file(name, 1, indent);
			size_t len = wcslen(rawPath) + wcslen(name) + 2;
			wchar_t* sub_path = (wchar_t*)malloc(len * sizeof(wchar_t));
			if (sub_path == NULL) {
				return 1;
			}

			swprintf(sub_path, len, L"%ls/%ls", rawPath, name);

			walk(sub_path, indent + 1);
		}
		else {
			print_file(name, 0, indent);
		}
	} while (FindNextFileW(hFind, &findData) != 0);

	FindClose(hFind);
	return 0;
}

int main(int argc, char* argv[]) {
	const wchar_t* path = L".";
	wchar_t* wideStr = NULL;

	int didMalloc = 0;

	if (argc > 1) {
		const char* src = argv[1];
		UINT codePage = GetConsoleCP();

		int wideLen = MultiByteToWideChar(codePage, 0, src, -1, NULL, 0);
		if (wideLen <= 0) {
			return 1;
		}

		wideStr = (wchar_t*)malloc((size_t)wideLen * sizeof(wchar_t));
		didMalloc = 1;
		if (wideStr == NULL) {
			return 1;
		}

		int written = MultiByteToWideChar(codePage, 0, src, -1, wideStr, wideLen);
		if (written > 0) {
			path = wideStr;
		}
	}

	int err = walk(path, 0);

	if (didMalloc) {
		free(wideStr);
		wideStr = NULL;
		path = NULL;
	}

	return err;
}