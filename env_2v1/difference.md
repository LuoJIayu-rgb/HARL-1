### Windows系统库函数需修改


❌ 1. SYSTEMTIME 和 GetSystemTime(acmi文件命名时)
这是 Win32 API，Linux 没有。
替代方案：使用 <chrono> 或 <time.h> 获取 UTC 时间。

❌ 2. strcpy_s, sprintf_s
这是 微软安全扩展函数，Linux 下没有。
替代方案：用 strncpy, snprintf 替代，或者直接用标准 strcpy, sprintf（注意长度检查）。

❌ 3. (*server).Open(...)
这个 Open 方法可能是你项目内部封装的网络接口，如果它底层用了 Windows Socket（Winsock），那也不能直接迁移。
替代方案：需要确认 Open 的实现是否跨平台，或重写为 POSIX socket。

❌ 4. TacViewFile_T.cpp中<windows.h>库替换
