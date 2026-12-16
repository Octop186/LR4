package main

import (
	"flag"
	"fmt"
	"os"
	"time"
)

func main() {
	readers := flag.Int("readers", 5, "количество читателей")
	writers := flag.Int("writers", 2, "количество писателей")
	iterations := flag.Int("iterations", 100, "число операций каждого участника")
	delayUs := flag.Int("delay-us", 50, "задержка внутри критической секции в микросекундах")
	mode := flag.String("mode", "both", "режим: both, readers или writers")
	flag.Parse()

	if *readers < 1 || *writers < 1 || *iterations < 1 || *delayUs < 0 {
		fmt.Fprintln(os.Stderr, "Читатели, писатели и итерации должны быть положительными; задержка неотрицательна.")
		os.Exit(1)
	}
	if *mode != "both" && *mode != "readers" && *mode != "writers" {
		fmt.Fprintln(os.Stderr, "Режим должен быть both, readers или writers.")
		os.Exit(1)
	}

	config := ScenarioConfig{Readers: *readers, Writers: *writers, Iterations: *iterations,
		Delay: time.Duration(*delayUs) * time.Microsecond}
	success := true
	fmt.Println("Задание 3. Проблема читателей и писателей")

	scenarios := []struct {
		mode  string
		title string
		lock  RWLock
	}{
		{"readers", "Приоритет читателей", &ReaderPriorityLock{}},
		{"writers", "Приоритет писателей", NewWriterPriorityLock()},
	}
	for _, scenario := range scenarios {
		if *mode != "both" && *mode != scenario.mode {
			continue
		}
		fmt.Printf("\n=== %s ===\n", scenario.title)
		result := runScenario(scenario.lock, config)
		printScenarioResult(result)
		success = success && result.Valid
	}
	if !success {
		os.Exit(2)
	}
}
