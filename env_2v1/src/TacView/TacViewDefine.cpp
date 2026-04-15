#include "./TacViewDefine.h"
#include <cstring>

// 安全的字符串拷贝函数
void safe_strcpy(char* dest, size_t dest_size, const char* src ) {
#if defined(_WIN32)
    strcpy_s(dest, dest_size, src);
#else
    strncpy(dest, src, dest_size);
    dest[dest_size - 1] = '\0'; // 确保终止
#endif
}

void safe_strncpy(char* dest, const char* src, size_t dest_size) {
#if defined(_WIN32) || defined(_MSC_VER)
    // Windows/MSVC 使用 strncpy_s
    strncpy_s(dest, dest_size, src, _TRUNCATE);
#else
    // Linux/macOS/GCC/Clang 使用 strncpy + 手动补 \0
    if (dest && dest_size > 0) {
        strncpy(dest, src, dest_size - 1);
        dest[dest_size - 1] = '\0';
    }
#endif
}
// 跨平台安全字符串函数
void safe_strcat(char* dest, size_t dest_size, const char* src) {
#if defined(_WIN32) || defined(_WIN64)
    strcat_s(dest, dest_size, src);
#else
    strncat(dest, src, dest_size - strlen(dest) - 1);
#endif
}
