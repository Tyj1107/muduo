// Use of this source code is governed by a BSD-style license
// that can be found in the License file.
//
// Author: Shuo Chen (chenshuo at chenshuo dot com)

#ifndef MUDUO_BASE_ANY_H
#define MUDUO_BASE_ANY_H

#include <memory>
#include <typeinfo>
#include <stdexcept>

namespace muduo
{

class Any
{
 public:
  Any() = default;

  template<typename T>
  Any(const T& value)
    : content_(new Holder<T>(value))
  {
  }

  /// @brief 构造函数：接受右值引用，支持移动语义
  /// @tparam T 推导出的参数类型（自动推断为左值引用或右值引用）
  /// @param value 万能引用，可接收左值或右值
  ///
  /// 设计原理：
  /// 1. template<typename T>: 函数模板，使Any能存储任意类型
  /// 2. T&& value: 万能引用（Universal Reference）
  ///    - 当传入左值时，T推导为T&，T&&折叠为T&（左值引用）
  ///    - 当传入右值时，T推导为T，T&&保持为T&&（右值引用）
  /// 3. std::decay<T>::type: 去除引用和const/volatile修饰，获取纯净的值类型
  ///    - 避免在Holder中存储引用类型（引用不能重新绑定）
  ///    - 确保总是存储对象的副本或移动后的对象
  /// 4. std::forward<T>(value): 完美转发
  ///    - 保持参数的原始值类别（左值/右值）
  ///    - 传入左值时调用Holder的拷贝构造
  ///    - 传入右值时调用Holder的移动构造（更高效）
  ///
  /// 示例：
  ///   std::string s = "hello";
  ///   Any a1(s);        // T推导为std::string&, 调用拷贝构造
  ///   Any a2("world");  // T推导为const char*, 调用拷贝构造
  ///   Any a3(std::move(s)); // T推导为std::string, 调用移动构造
  template<typename T>
  Any(T&& value)
    : content_(new Holder<typename std::decay<T>::type>(std::forward<T>(value)))
  {
  }

  Any(const Any& other)
    : content_(other.content_ ? other.content_->clone() : nullptr)
  {
  }

  Any(Any&& other) noexcept
    : content_(std::move(other.content_))
  {
  }

  ~Any() = default;

  Any& operator=(const Any& rhs)
  {
    Any tmp(rhs);
    swap(tmp);
    return *this;
  }

  Any& operator=(Any&& rhs) noexcept
  {
    content_ = std::move(rhs.content_);
    return *this;
  }

  bool empty() const noexcept
  {
    return !content_;
  }

  void clear() noexcept
  {
    content_.reset();
  }

  const std::type_info& type() const noexcept
  {
    return content_ ? content_->type() : typeid(void);
  }

  template<typename T>
  const T* cast() const
  {
    if (!content_ || type() != typeid(T))
      return nullptr;
    return &static_cast<Holder<T>*>(content_.get())->held;
  }

  template<typename T>
  T* cast()
  {
    if (!content_ || type() != typeid(T))
      return nullptr;
    return &static_cast<Holder<T>*>(content_.get())->held;
  }

  void swap(Any& other) noexcept
  {
    content_.swap(other.content_);
  }

 private:
  struct Placeholder
  {
    virtual ~Placeholder() = default;
    virtual const std::type_info& type() const = 0;
    virtual std::unique_ptr<Placeholder> clone() const = 0;
  };

  template<typename T>
  struct Holder : public Placeholder
  {
    typedef T type;

    Holder(const T& value)
      : held(value)
    {
    }

    Holder(T&& value)
      : held(std::move(value))
    {
    }

    virtual const std::type_info& type() const override
    {
      return typeid(T);
    }

    virtual std::unique_ptr<Placeholder> clone() const override
    {
      return std::unique_ptr<Placeholder>(new Holder(held));
    }

    T held;
  };

  std::unique_ptr<Placeholder> content_;
};

template<typename T, typename... Args>
Any make_any(Args&&... args)
{
  return Any(T(std::forward<Args>(args)...));
}

template<typename T>
T any_cast(const Any& operand)
{
  auto p = operand.cast<T>();
  if (!p)
    throw std::bad_cast();
  return *p;
}

template<typename T>
T any_cast(Any& operand)
{
  auto p = operand.cast<T>();
  if (!p)
    throw std::bad_cast();
  return *p;
}

template<typename T>
T any_cast(Any&& operand)
{
  auto p = operand.cast<T>();
  if (!p)
    throw std::bad_cast();
  return std::move(*p);
}

template<typename T>
const T* any_cast(const Any* operand)
{
  return operand ? operand->cast<T>() : nullptr;
}

template<typename T>
T* any_cast(Any* operand)
{
  return operand ? operand->cast<T>() : nullptr;
}

inline void swap(Any& lhs, Any& rhs) noexcept
{
  lhs.swap(rhs);
}

}  // namespace muduo

#endif  // MUDUO_BASE_ANY_H
