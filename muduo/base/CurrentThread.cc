// Use of this source code is governed by a BSD-style license
// that can be found in the License file.
//
// Author: Shuo Chen (chenshuo at chenshuo dot com)

#include "muduo/base/CurrentThread.h"

#include <cxxabi.h>
#include <execinfo.h>
#include <stdlib.h>

namespace muduo
{
namespace CurrentThread
{
// thread_local 是 C++11 标准的线程局部存储（TLS）关键字
// 每个线程拥有这些变量的独立副本，访问时无需加锁
// 
// 关于 __thread 与 thread_local 的区别：
// 1. __thread 是 GCC/Clang 的编译器扩展关键字，非标准
// 2. thread_local 是 C++11 引入的标准关键字
// 3. 两者功能等价，但 thread_local 具有更好的可移植性
// 4. thread_local 支持带构造函数的类类型，__thread 仅支持 POD 类型
// 5. 对于基本类型（如 int、char 数组），两者性能完全相同
//
// 结论：可以且推荐将 __thread 替换为 thread_local，因为：
// - muduo 已要求 C++11 或更高版本
// - thread_local 是标准写法，代码更规范
// - 不会带来任何性能损失
// - 提高代码的可移植性和可读性
thread_local int t_cachedTid = 0;         // 线程 ID 缓存，0 表示未初始化
thread_local char t_tidString[32];        // 线程 ID 格式化字符串缓冲区
thread_local int t_tidStringLength = 6;   // 格式化字符串长度（初始值为 6，对应 "     \0"）
thread_local const char* t_threadName = "unknown";  // 线程名称，默认为 "unknown"

static_assert(std::is_same<int, pid_t>::value, "pid_t should be int");

string stackTrace(bool demangle)
{
  string stack;
  const int max_frames = 200;
  void* frame[max_frames];
  int nptrs = ::backtrace(frame, max_frames);
  char** strings = ::backtrace_symbols(frame, nptrs);
  if (strings)
  {
    size_t len = 256;
    char* demangled = demangle ? static_cast<char*>(::malloc(len)) : nullptr;
    for (int i = 1; i < nptrs; ++i)  // skipping the 0-th, which is this function
    {
      if (demangle)
      {
        // https://panthema.net/2008/0901-stacktrace-demangled/
        // bin/exception_test(_ZN3Bar4testEv+0x79) [0x401909]
        char* left_par = nullptr;
        char* plus = nullptr;
        for (char* p = strings[i]; *p; ++p)
        {
          if (*p == '(')
            left_par = p;
          else if (*p == '+')
            plus = p;
        }

        if (left_par && plus)
        {
          *plus = '\0';
          int status = 0;
          char* ret = abi::__cxa_demangle(left_par+1, demangled, &len, &status);
          *plus = '+';
          if (status == 0)
          {
            demangled = ret;  // ret could be realloc()
            stack.append(strings[i], left_par+1);
            stack.append(demangled);
            stack.append(plus);
            stack.push_back('\n');
            continue;
          }
        }
      }
      // Fallback to mangled names
      stack.append(strings[i]);
      stack.push_back('\n');
    }
    free(demangled);
    free(strings);
  }
  return stack;
}

}  // namespace CurrentThread
}  // namespace muduo
