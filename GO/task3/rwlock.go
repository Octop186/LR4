package main

import "sync"

type RWLock interface {
	RLock()
	RUnlock()
	Lock()
	Unlock()
}

type ReaderPriorityLock struct {
	resource      sync.Mutex
	readersMu     sync.Mutex
	activeReaders int
}

func (rw *ReaderPriorityLock) RLock() {
	rw.readersMu.Lock()
	rw.activeReaders++
	if rw.activeReaders == 1 {
		rw.resource.Lock()
	}
	rw.readersMu.Unlock()
}
func (rw *ReaderPriorityLock) RUnlock() {
	rw.readersMu.Lock()
	rw.activeReaders--
	if rw.activeReaders == 0 {
		rw.resource.Unlock()
	}
	rw.readersMu.Unlock()
}
func (rw *ReaderPriorityLock) Lock()   { rw.resource.Lock() }
func (rw *ReaderPriorityLock) Unlock() { rw.resource.Unlock() }

type WriterPriorityLock struct {
	mu             sync.Mutex
	changed        *sync.Cond
	activeReaders  int
	waitingWriters int
	activeWriter   bool
}

func NewWriterPriorityLock() *WriterPriorityLock {
	rw := &WriterPriorityLock{}
	rw.changed = sync.NewCond(&rw.mu)
	return rw
}
func (rw *WriterPriorityLock) RLock() {
	rw.mu.Lock()
	for rw.activeWriter || rw.waitingWriters > 0 {
		rw.changed.Wait()
	}
	rw.activeReaders++
	rw.mu.Unlock()
}
func (rw *WriterPriorityLock) RUnlock() {
	rw.mu.Lock()
	rw.activeReaders--
	if rw.activeReaders == 0 {
		rw.changed.Broadcast()
	}
	rw.mu.Unlock()
}
func (rw *WriterPriorityLock) Lock() {
	rw.mu.Lock()
	rw.waitingWriters++
	for rw.activeWriter || rw.activeReaders > 0 {
		rw.changed.Wait()
	}
	rw.waitingWriters--
	rw.activeWriter = true
	rw.mu.Unlock()
}
func (rw *WriterPriorityLock) Unlock() {
	rw.mu.Lock()
	rw.activeWriter = false
	rw.changed.Broadcast()
	rw.mu.Unlock()
}
