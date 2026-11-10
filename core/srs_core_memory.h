#pragma once

#include <stdint.h>
#include <stddef.h>

template <typename T>
class SrsUniquePtr
{
public:
    SrsUniquePtr(T* ptr = nullptr, void (*deleter)(T*) = nullptr)
    {
        _ptr = ptr;
        _deleter = deleter;
    }

    virtual ~SrsUniquePtr()
    {
        if (_ptr)
        {
            if (_deleter) {
                _deleter(_ptr);
            } else {
                delete _ptr;
            }
        }
    }

    T* get()
    {
        return _ptr;
    }

    T* operator->()
    {
        return _ptr;
    }

    T& operator*()
    {
        return *_ptr;
    }

    operator bool() const
    {
        return !(_ptr == nullptr);
    }

private:
    SrsUniquePtr(const SrsUniquePtr&);
    SrsUniquePtr(SrsUniquePtr&&);
    SrsUniquePtr<T>& operator=(const SrsUniquePtr&);
    SrsUniquePtr<T>& operator=(SrsUniquePtr&&);

private:
    T* _ptr;
    void (*_deleter)(T*);
};

template <typename T>
class SrsUniquePtr<T[]>
{
public:
    SrsUniquePtr(T* ptr = nullptr)
    {
        _ptr = ptr;
    }

    virtual ~SrsUniquePtr()
    {
        if (_ptr) {
            delete[] _ptr;
        }
    }

    T* get()
    {
        return _ptr;
    }

    T& operator[](size_t index)
    {
        return _ptr[index];
    }

    const T& operator[](size_t index) const 
    {
        return _ptr[index];
    }

    T& operator*()
    {
        return *_ptr;
    }

    operator bool() const
    {
        return !(_ptr == nullptr);
    }

private:
    SrsUniquePtr(const SrsUniquePtr&);
    SrsUniquePtr(SrsUniquePtr&&);
    SrsUniquePtr<T>& operator=(const SrsUniquePtr&);
    SrsUniquePtr<T>& operator=(SrsUniquePtr&&);

private:
    T* _ptr;
};

template <typename T>
class SrsSharedPtr
{
public:
    SrsSharedPtr(T* ptr = nullptr)
    {
        _ptr = ptr;
        _ref_count = new uint32_t(1);
    }

    SrsSharedPtr(const SrsSharedPtr<T>& other)
    {
        copy(other);
    }

    SrsSharedPtr(SrsSharedPtr<T>&& other)
    {
        move(other);
    }

    SrsSharedPtr<T>& operator=(const SrsSharedPtr<T>& other)
    {
        if (this != &other) {
            reset();
            copy(other);
        }

        return *this;
    }

    SrsSharedPtr<T>& operator=(SrsSharedPtr<T>&& other)
    {
        if (this != &other) {
            reset();
            move(other);
        }

        return *this;
    }

    ~SrsSharedPtr()
    {
        reset();
    }

    T* get()
    {
        return _ptr;
    }

    T* operator->()
    {
        return _ptr;
    }

private:
    void copy(const SrsSharedPtr<T>& other)
    {
        _ptr = other._ptr;
        _ref_count = other._ref_count;
        if (_ref_count) {
            (*_ref_count)++;
        }
    }

    void reset()
    {
        if (_ref_count == 0) return;

        (*_ref_count)--;
        if (*_ref_count == 0) {
            delete _ptr;
            delete _ref_count;

            _ptr = nullptr;
            _ref_count = nullptr;
        }
    }

    void move(SrsSharedPtr<T>& other)
    {
        _ptr = other._ptr;
        _ref_count = other._ref_count;

        other._ptr = nullptr;
        other._ref_count = nullptr;
    }

public:
    T& operator*()
    {
        return *_ptr;
    }

    operator bool() const
    {
        return !(_ptr == nullptr);
    }

private:
    T* _ptr;
    uint32_t* _ref_count;
};