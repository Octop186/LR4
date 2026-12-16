package main

import (
	"fmt"
	"math/rand"
	"runtime"
	"sync"
	"sync/atomic"
	"time"
)

type LockBenchmarkResult struct {
	Name       string
	Operations int
	Elapsed    time.Duration
	Valid      bool
}

type CoordinationBenchmarkResult struct {
	Name      string
	Completed int
	Elapsed   time.Duration
}

func benchmarkLock(name string, lock Locker, threads, iterations int) LockBenchmarkResult {
	shared := make([]byte, 0, threads*iterations)
	start := make(chan struct{})
	var wg sync.WaitGroup
	var ready sync.WaitGroup
	wg.Add(threads)
	ready.Add(threads)

	for workerID := 0; workerID < threads; workerID++ {
		go func(id int) {
			defer wg.Done()
			random := rand.New(rand.NewSource(time.Now().UnixNano() + int64(id+1)*7919))
			ready.Done()
			<-start
			for i := 0; i < iterations; i++ {
				symbol := byte(random.Intn(94) + 33)
				lock.Lock()
				shared = append(shared, symbol)
				lock.Unlock()
			}
		}(workerID)
	}

	ready.Wait()
	started := time.Now()
	close(start)
	wg.Wait()
	elapsed := time.Since(started)

	valid := len(shared) == threads*iterations
	for _, symbol := range shared {
		if symbol < 33 || symbol > 126 {
			valid = false
			break
		}
	}
	return LockBenchmarkResult{Name: name, Operations: len(shared), Elapsed: elapsed, Valid: valid}
}

func benchmarkBarrier(threads, rounds int) CoordinationBenchmarkResult {
	barrier := NewBarrier(threads + 1)
	var wg sync.WaitGroup
	wg.Add(threads)
	for i := 0; i < threads; i++ {
		go func() {
			defer wg.Done()
			for round := 0; round < rounds; round++ {
				barrier.Wait()
			}
		}()
	}

	started := time.Now()
	for round := 0; round < rounds; round++ {
		barrier.Wait()
	}
	wg.Wait()
	return CoordinationBenchmarkResult{Name: "Barrier", Completed: threads * rounds, Elapsed: time.Since(started)}
}

func benchmarkSpinWait(threads int) CoordinationBenchmarkResult {
	var release atomic.Bool
	var ready atomic.Int32
	var completed atomic.Int32
	var wg sync.WaitGroup
	wg.Add(threads)
	for i := 0; i < threads; i++ {
		go func() {
			defer wg.Done()
			ready.Add(1)
			for !release.Load() {
				runtime.Gosched()
			}
			completed.Add(1)
		}()
	}
	for int(ready.Load()) != threads {
		runtime.Gosched()
	}
	started := time.Now()
	release.Store(true)
	for int(completed.Load()) != threads {
		runtime.Gosched()
	}
	wg.Wait()
	return CoordinationBenchmarkResult{Name: "SpinWait", Completed: threads, Elapsed: time.Since(started)}
}

func printLockResult(result LockBenchmarkResult) {
	status := "ОШИБКА"
	if result.Valid {
		status = "OK"
	}
	fmt.Printf("%s: операций=%d, время=%s, проверка=%s\n", result.Name, result.Operations, result.Elapsed, status)
}

func printCoordinationResult(result CoordinationBenchmarkResult) {
	fmt.Printf("%s: завершено фаз/потоков=%d, время=%s\n", result.Name, result.Completed, result.Elapsed)
}
