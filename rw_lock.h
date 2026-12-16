#pragma once

#include <condition_variable>
#include <mutex>
#include <semaphore>

class IRWLock {
public:
    virtual ~IRWLock() = default;
    virtual void lockRead() = 0;
    virtual void unlockRead() = 0;
    virtual void lockWrite() = 0;
    virtual void unlockWrite() = 0;
};

class ReaderPriorityLock final : public IRWLock {
private:
    std::binary_semaphore resource_{1};
    std::mutex readersMutex_;
    int activeReaders_ = 0;
public:
    void lockRead() override;
    void unlockRead() override;
    void lockWrite() override;
    void unlockWrite() override;
};

class WriterPriorityLock final : public IRWLock {
private:
    std::mutex stateMutex_;
    std::condition_variable stateChanged_;
    int activeReaders_ = 0;
    int waitingWriters_ = 0;
    bool activeWriter_ = false;
public:
    void lockRead() override;
    void unlockRead() override;
    void lockWrite() override;
    void unlockWrite() override;
};
