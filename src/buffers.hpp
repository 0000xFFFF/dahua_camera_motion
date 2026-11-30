#pragma once

#include <array>
#include <atomic>
#include <opencv2/opencv.hpp>
#include <optional>

template <typename T, size_t Size>
class LockFreeRingBuffer {
  private:
    std::array<T, Size> m_buffer;
    std::atomic<size_t> m_head{0};
    std::atomic<size_t> m_tail{0};

  public:
    bool push(T item)
    {
        size_t current_head = m_head.load(std::memory_order_relaxed);
        size_t next_head = (current_head + 1) % Size;

        if (next_head == m_tail.load(std::memory_order_acquire))
            return false; // Buffer full

        m_buffer[current_head] = std::move(item);
        m_head.store(next_head, std::memory_order_release);
        return true;
    }

    std::optional<T> pop()
    {
        size_t current_tail = m_tail.load(std::memory_order_relaxed);
        size_t current_head = m_head.load(std::memory_order_acquire);

        if (current_head == current_tail)
            return std::nullopt; // Buffer empty

        T item = std::move(m_buffer[current_tail]);
        m_tail.store((current_tail + 1) % Size, std::memory_order_release);
        return item;
    }
};

// Ensure LockFreeRingBuffer works with cv::UMat
// If it uses std::optional or similar, cv::UMat should work as-is since it's copyable

class DoubleBufferMat {
  private:
    cv::Mat buffers[2];
    std::atomic<int> activeBuffer{0}; // read buffer

  public:
    DoubleBufferMat() {}
    DoubleBufferMat(cv::Mat initialData)
    {
        buffers[0] = initialData.clone();
        buffers[1] = initialData.clone();
    }

    // Writer updates the non-active buffer and then swaps
    void update(const cv::Mat& frame)
    {
        int writeIndex = 1 - activeBuffer.load(std::memory_order_acquire);
        buffers[writeIndex] = frame.clone();
        activeBuffer.store(writeIndex, std::memory_order_release);
    }

    // Reader reads from the active buffer
    cv::Mat get() const
    {
        int readIndex = activeBuffer.load(std::memory_order_acquire);
        return buffers[readIndex].clone(); // Return a copy
    }
};

class DoubleBufferVec {
  private:
    std::vector<int> buffers[2];
    int activeBuffer = 0;
    mutable std::mutex mutex;

  public:
    DoubleBufferVec() = default;

    explicit DoubleBufferVec(const std::vector<int>& initialData)
    {
        buffers[0] = initialData;
        buffers[1] = initialData;
    }

    void update(const std::vector<int>& newData)
    {
        std::lock_guard<std::mutex> lock(mutex);

        int writeIndex = 1 - activeBuffer;

        buffers[writeIndex] = newData;

        activeBuffer = writeIndex;
    }

    std::vector<int> get() const
    {
        std::lock_guard<std::mutex> lock(mutex);

        return buffers[activeBuffer];
    }

    void move_to_front(int value)
    {
        std::lock_guard<std::mutex> lock(mutex);

        const auto& current = buffers[activeBuffer];

        std::vector<int> next;
        next.reserve(current.size());
        next.push_back(value);

        for (int item : current) {
            if (item != value) {
                next.push_back(item);
            }
        }

        int writeIndex = 1 - activeBuffer;
        buffers[writeIndex] = std::move(next);
        activeBuffer = writeIndex;
    }
};

template <typename T>
class DoubleBuffer {
  private:
    std::array<T, 2> buffers;
    std::atomic<int> activeBuffer{0}; // read buffer

  public:
    DoubleBuffer() = default;

    explicit DoubleBuffer(const T& initialData)
    {
        buffers[0] = cloneData(initialData);
        buffers[1] = cloneData(initialData);
    }

    void update(const T& data)
    {
        int writeIndex = 1 - activeBuffer.load(std::memory_order_acquire);
        buffers[writeIndex] = cloneData(data);
        activeBuffer.store(writeIndex, std::memory_order_release);
    }

    T get() const
    {
        int readIndex = activeBuffer.load(std::memory_order_acquire);
        return cloneData(buffers[readIndex]);
    }

  private:
    T cloneData(const T& data) const
    {
        return T(data);
    }
};
