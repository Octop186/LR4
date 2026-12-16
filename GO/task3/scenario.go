package main

import (
	"fmt"
	"sync"
	"sync/atomic"
	"time"
)

type ScenarioConfig struct {
	Readers    int
	Writers    int
	Iterations int
	Delay      time.Duration
}

type ScenarioResult struct {
	ReadOperations  int64
	WriteOperations int64
	FinalValue      int64
	ReadChecksum    int64
	Violations      int64
	Elapsed         time.Duration
	Valid           bool
}

func runScenario(lock RWLock, config ScenarioConfig) ScenarioResult {
	var sharedValue int64
	var readOperations, writeOperations, readChecksum int64
	var readersInside, writerInside, violations int64
	start := make(chan struct{})
	var wg sync.WaitGroup
	wg.Add(config.Readers + config.Writers)
	started := time.Now()

	for i := 0; i < config.Readers; i++ {
		go func() {
			defer wg.Done()
			<-start
			for j := 0; j < config.Iterations; j++ {
				lock.RLock()
				atomic.AddInt64(&readersInside, 1)
				if atomic.LoadInt64(&writerInside) != 0 {
					atomic.AddInt64(&violations, 1)
				}
				current := sharedValue
				atomic.AddInt64(&readChecksum, current)
				if config.Delay > 0 {
					time.Sleep(config.Delay)
				}
				atomic.AddInt64(&readersInside, -1)
				lock.RUnlock()
				atomic.AddInt64(&readOperations, 1)
			}
		}()
	}

	for i := 0; i < config.Writers; i++ {
		go func() {
			defer wg.Done()
			<-start
			for j := 0; j < config.Iterations; j++ {
				lock.Lock()
				if atomic.SwapInt64(&writerInside, 1) != 0 || atomic.LoadInt64(&readersInside) != 0 {
					atomic.AddInt64(&violations, 1)
				}
				sharedValue++
				if config.Delay > 0 {
					time.Sleep(config.Delay)
				}
				atomic.StoreInt64(&writerInside, 0)
				lock.Unlock()
				atomic.AddInt64(&writeOperations, 1)
			}
		}()
	}

	close(start)
	wg.Wait()
	result := ScenarioResult{
		ReadOperations:  atomic.LoadInt64(&readOperations),
		WriteOperations: atomic.LoadInt64(&writeOperations),
		FinalValue:      sharedValue,
		ReadChecksum:    atomic.LoadInt64(&readChecksum),
		Violations:      atomic.LoadInt64(&violations),
		Elapsed:         time.Since(started),
	}
	expectedReads := int64(config.Readers * config.Iterations)
	expectedWrites := int64(config.Writers * config.Iterations)
	result.Valid = result.ReadOperations == expectedReads && result.WriteOperations == expectedWrites &&
		result.FinalValue == expectedWrites && result.Violations == 0
	return result
}

func printScenarioResult(result ScenarioResult) {
	fmt.Printf("Операций чтения: %d\n", result.ReadOperations)
	fmt.Printf("Операций записи: %d\n", result.WriteOperations)
	fmt.Printf("Итоговое значение: %d\n", result.FinalValue)
	fmt.Printf("Контрольная сумма чтений: %d\n", result.ReadChecksum)
	fmt.Printf("Нарушений взаимного исключения: %d\n", result.Violations)
	fmt.Printf("Время выполнения: %s\n", result.Elapsed)
	if result.Valid {
		fmt.Println("Проверка: УСПЕШНО")
	} else {
		fmt.Println("Проверка: ОШИБКА")
	}
}
