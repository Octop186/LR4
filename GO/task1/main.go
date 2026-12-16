package main

import (
	"flag"
	"fmt"
	"os"
)

func main() {
	threads := flag.Int("threads", 4, "количество горутин")
	iterations := flag.Int("iterations", 50000, "число символов на горутину")
	barrierRounds := flag.Int("barrier-rounds", 1000, "число фаз барьера")
	flag.Parse()

	if *threads < 1 || *threads > 256 || *iterations < 1 || *barrierRounds < 1 {
		fmt.Fprintln(os.Stderr, "Параметры должны быть положительными; threads не больше 256.")
		os.Exit(1)
	}

	fmt.Println("Задание 1. Генерация случайных ASCII-символов в горутинах")
	fmt.Printf("Горутин: %d, символов на горутину: %d\n\n", *threads, *iterations)

	results := []LockBenchmarkResult{
		benchmarkLock("Mutex", &MutexLocker{}, *threads, *iterations),
		benchmarkLock("Semaphore", NewSemaphoreLocker(), *threads, *iterations),
		benchmarkLock("SpinLock", &SpinLocker{}, *threads, *iterations),
		benchmarkLock("Monitor", NewMonitorLocker(), *threads, *iterations),
	}
	allValid := true
	for _, result := range results {
		printLockResult(result)
		allValid = allValid && result.Valid
	}

	fmt.Println("\nОтдельные механизмы координации (время не сравнивается напрямую с блокировками):")
	printCoordinationResult(benchmarkBarrier(*threads, *barrierRounds))
	printCoordinationResult(benchmarkSpinWait(*threads))

	if !allValid {
		os.Exit(2)
	}
}
