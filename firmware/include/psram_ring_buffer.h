#pragma once

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <string.h>

// Bộ đệm vòng (Ring Buffer) đa luồng cấp phát ưu tiên trên 8MB Octal PSRAM
class PsramRingBuffer {
public:
    PsramRingBuffer() = default;

    ~PsramRingBuffer() {
        if (buffer_ != nullptr) {
            heap_caps_free(buffer_);
            buffer_ = nullptr;
        }
        if (mutex_ != nullptr) {
            vSemaphoreDelete(mutex_);
            mutex_ = nullptr;
        }
    }

    bool init(size_t capacityBytes) {
        if (capacityBytes == 0) return false;
        if (mutex_ == nullptr) {
            mutex_ = xSemaphoreCreateMutex();
            if (mutex_ == nullptr) return false;
        }

        // Ưu tiên cấp phát trên Octal PSRAM (SPIRAM), dự phòng RAM thường nếu chạy mô phỏng
        buffer_ = static_cast<uint8_t*>(
            heap_caps_malloc(capacityBytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)
        );
        if (buffer_ == nullptr) {
            buffer_ = static_cast<uint8_t*>(
                heap_caps_malloc(capacityBytes, MALLOC_CAP_8BIT)
            );
        }
        if (buffer_ == nullptr) {
            return false;
        }

        capacity_ = capacityBytes;
        head_ = 0;
        tail_ = 0;
        size_ = 0;
        return true;
    }

    // Ghi dữ liệu vào bộ đệm; nếu đầy sẽ ghi phần còn trống và trả về số byte thực tế đã ghi
    size_t write(const uint8_t* data, size_t len) {
        if (buffer_ == nullptr || data == nullptr || len == 0) return 0;
        size_t written = 0;

        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(20)) == pdTRUE) {
            size_t space = capacity_ - size_;
            written = (len <= space) ? len : space;

            if (written > 0) {
                size_t firstChunk = capacity_ - head_;
                if (firstChunk > written) firstChunk = written;
                memcpy(buffer_ + head_, data, firstChunk);

                size_t secondChunk = written - firstChunk;
                if (secondChunk > 0) {
                    memcpy(buffer_, data + firstChunk, secondChunk);
                }

                head_ = (head_ + written) % capacity_;
                size_ += written;
            }
            xSemaphoreGive(mutex_);
        }
        return written;
    }

    // Đọc tối đa maxLen byte ra dest và giải phóng chỗ trống trong bộ đệm
    size_t read(uint8_t* dest, size_t maxLen) {
        if (buffer_ == nullptr || dest == nullptr || maxLen == 0) return 0;
        size_t toRead = 0;

        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(20)) == pdTRUE) {
            toRead = (maxLen <= size_) ? maxLen : size_;

            if (toRead > 0) {
                size_t firstChunk = capacity_ - tail_;
                if (firstChunk > toRead) firstChunk = toRead;
                memcpy(dest, buffer_ + tail_, firstChunk);

                size_t secondChunk = toRead - firstChunk;
                if (secondChunk > 0) {
                    memcpy(dest + firstChunk, buffer_, secondChunk);
                }

                tail_ = (tail_ + toRead) % capacity_;
                size_ -= toRead;
            }
            xSemaphoreGive(mutex_);
        }
        return toRead;
    }

    // Xóa tức thì toàn bộ dữ liệu tồn đọng (phục vụ Barge-in ngắt lời AI)
    void clear() {
        if (mutex_ == nullptr) return;
        if (xSemaphoreTake(mutex_, portMAX_DELAY) == pdTRUE) {
            head_ = 0;
            tail_ = 0;
            size_ = 0;
            xSemaphoreGive(mutex_);
        }
    }

    size_t available() const {
        if (mutex_ == nullptr) return 0;
        size_t avail = 0;
        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) == pdTRUE) {
            avail = size_;
            xSemaphoreGive(mutex_);
        }
        return avail;
    }

    size_t freeSpace() const {
        if (mutex_ == nullptr) return 0;
        size_t space = 0;
        if (xSemaphoreTake(mutex_, pdMS_TO_TICKS(10)) == pdTRUE) {
            space = capacity_ - size_;
            xSemaphoreGive(mutex_);
        }
        return space;
    }

private:
    uint8_t* buffer_ = nullptr;
    size_t capacity_ = 0;
    size_t head_ = 0;
    size_t tail_ = 0;
    size_t size_ = 0;
    SemaphoreHandle_t mutex_ = nullptr;
};
