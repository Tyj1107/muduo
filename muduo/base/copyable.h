#ifndef MUDUO_BASE_COPYABLE_H
#define MUDUO_BASE_COPYABLE_H

namespace muduo
{

/// A tag class emphasises the objects are copyable.
/// The empty base class optimization applies.
/// Any derived class of copyable should be a value type.
class copyable
{
 protected:
  copyable() = default;
  ~copyable() = default;
};

/// A tag class emphasises the objects are non-copyable.
/// Use this as a private base class to prevent copying.
class noncopyable
{
 public:
  noncopyable(const noncopyable&) = delete;
  noncopyable& operator=(const noncopyable&) = delete;
  
 protected:
  noncopyable() = default;
  ~noncopyable() = default;
  
  // Allow move operations if needed
  noncopyable(noncopyable&&) = default;
  noncopyable& operator=(noncopyable&&) = default;
};

}  // namespace muduo

#endif  // MUDUO_BASE_COPYABLE_H
