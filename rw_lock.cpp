#include "rw_lock.h"

void ReaderPriorityLock::lockRead() {
    std::lock_guard<std::mutex> guard(readersMutex_);
    if (activeReaders_ == 0) resource_.acquire();
    ++activeReaders_;
}

void ReaderPriorityLock::unlockRead() {
    std::lock_guard<std::mutex> guard(readersMutex_);
    --activeReaders_;
    if (activeReaders_ == 0) resource_.release();
}

void ReaderPriorityLock::lockWrite() { resource_.acquire(); }
void ReaderPriorityLock::unlockWrite() { resource_.release(); }

void WriterPriorityLock::lockRead() {
    std::unique_lock<std::mutex> lock(stateMutex_);
    stateChanged_.wait(lock, [this] { return !activeWriter_ && waitingWriters_ == 0; });
    ++activeReaders_;
}

void WriterPriorityLock::unlockRead() {
    std::lock_guard<std::mutex> lock(stateMutex_);
    --activeReaders_;
    if (activeReaders_ == 0) stateChanged_.notify_all();
}

void WriterPriorityLock::lockWrite() {
    std::unique_lock<std::mutex> lock(stateMutex_);
    ++waitingWriters_;
    stateChanged_.wait(lock, [this] { return !activeWriter_ && activeReaders_ == 0; });
    --waitingWriters_;
    activeWriter_ = true;
}

void WriterPriorityLock::unlockWrite() {
    std::lock_guard<std::mutex> lock(stateMutex_);
    activeWriter_ = false;
    stateChanged_.notify_all();
}
