package main

import (
	"runtime"
	"sync"
	"sync/atomic"
)

type Locker interface {
	Lock()
	Unlock()
}

type MutexLocker struct{ mu sync.Mutex }

func (l *MutexLocker) Lock()   { l.mu.Lock() }
func (l *MutexLocker) Unlock() { l.mu.Unlock() }

type SemaphoreLocker struct{ tokens chan struct{} }

func NewSemaphoreLocker() *SemaphoreLocker {
	tokens := make(chan struct{}, 1)
	tokens <- struct{}{}
	return &SemaphoreLocker{tokens: tokens}
}
func (l *SemaphoreLocker) Lock()   { <-l.tokens }
func (l *SemaphoreLocker) Unlock() { l.tokens <- struct{}{} }

type SpinLocker struct{ held atomic.Bool }

func (l *SpinLocker) Lock() {
	for !l.held.CompareAndSwap(false, true) {
		runtime.Gosched()
	}
}
func (l *SpinLocker) Unlock() { l.held.Store(false) }

type MonitorLocker struct {
	mu      sync.Mutex
	changed *sync.Cond
	busy    bool
}

func NewMonitorLocker() *MonitorLocker {
	l := &MonitorLocker{}
	l.changed = sync.NewCond(&l.mu)
	return l
}
func (l *MonitorLocker) Lock() {
	l.mu.Lock()
	for l.busy {
		l.changed.Wait()
	}
	l.busy = true
	l.mu.Unlock()
}
func (l *MonitorLocker) Unlock() {
	l.mu.Lock()
	l.busy = false
	l.changed.Signal()
	l.mu.Unlock()
}
