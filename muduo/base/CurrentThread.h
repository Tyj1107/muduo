// Use of this source code is governed by a BSD-style license
// that can be found in the License file.
//
// Author: Shuo Chen (chenshuo at chenshuo dot com)

#ifndef MUDUO_BASE_CURRENTTHREAD_H
#define MUDUO_BASE_CURRENTTHREAD_H

#include "muduo/base/Types.h"

namespace muduo
{
namespace CurrentThread
{
  // internal
  // thread_local 是 C++11 标准的关键字，用于声明线程局部存储（TLS）变量
  // 每个线程都有该变量的独立副本，访问时无需加锁，零竞争开销
  // 等价于 GCC 的 __thread 扩展关键字，但 thread_local 是标准写法
  // 
  // TLS 变量的特点：
  // 1. 每个线程拥有独立的变量实例
  // 2. 线程间互不干扰，无需同步机制
  // 3. 访问速度快，通常通过 FS/GS 段寄存器直接寻址
  // 4. 适用于高频访问的线程私有数据（如线程 ID、错误码 errno 等）
  extern thread_local int t_cachedTid;        // 缓存线程 ID，初始为 0，首次使用时通过系统调用获取
  extern thread_local char t_tidString[32];   // 线程 ID 的格式化字符串，用于日志输出（如 " 1234 "）
  extern thread_local int t_tidStringLength;  // 格式化字符串的长度
  extern thread_local const char* t_threadName; // 线程名称，默认为 "unknown"
  
  // 初始化线程 ID 缓存：通过 syscall(SYS_gettid) 获取真实线程 ID 并更新所有缓存变量
  void cacheTid();

  // 获取当前线程 ID（带缓存优化）
  // 使用 __builtin_expect 进行分支预测优化：
  // - 提示编译器 t_cachedTid == 0 的情况很少发生（首次调用时）
  // - 后续调用直接返回缓存值，避免系统调用开销
  // 这是典型的惰性初始化（Lazy Initialization）模式
  inline int tid()
  {
    if (__builtin_expect(t_cachedTid == 0, 0))
    {
      cacheTid();
    }
    return t_cachedTid;
  }

  // 获取线程 ID 的格式化字符串（用于日志记录）
  // 返回格式："XXXXX "（5 位数字 + 空格），不足 5 位时左补空格
  inline const char* tidString() // for logging
  {
    return t_tidString;
  }

  // 获取线程 ID 格式化字符串的长度（用于日志记录）
  inline int tidStringLength() // for logging
  {
    return t_tidStringLength;
  }

  // 获取当前线程名称
  inline const char* name()
  {
    return t_threadName;
  }

  // 判断当前线程是否为主线程（线程 ID 等于进程 ID）
  bool isMainThread();

  // 休眠指定微秒数（主要用于测试）
  void sleepUsec(int64_t usec);  // for testing

  // 获取当前线程的堆栈跟踪信息
  // demangle=true 时会尝试还原 C++ 符号名（如将 _ZN3Bar4testEv 还原为 Bar::test()）
  string stackTrace(bool demangle);
}  // namespace CurrentThread
}  // namespace muduo

#endif  // MUDUO_BASE_CURRENTTHREAD_H
