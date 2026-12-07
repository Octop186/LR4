#include "rw_lock.h"

void ReaderPriorityLock::lockRead() {
    readersMutex_.lock();
    ++activeReaders_;
    if (activeReaders_ == 1) resourceMutex_.lock();
    readersMutex_.unlock();
}

void ReaderPriorityLock::unlockRead() {
    readersMutex_.lock();
    --activeReaders_;
    if (activeReaders_ == 0) resourceMutex_.unlock();
    readersMutex_.unlock();
}

void ReaderPriorityLock::lockWrite() { resourceMutex_.lock(); }
void ReaderPriorityLock::unlockWrite() { resourceMutex_.unlock(); }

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
