package main

import (
	"flag"
	"fmt"
	"os"
	"time"
)

func main() {
	fileName := flag.String("file", "stores.csv", "путь к CSV-файлу")
	threads := flag.Int("threads", 4, "количество горутин")
	flag.Parse()
	if *threads < 1 || *threads > 256 {
		fmt.Fprintln(os.Stderr, "Количество горутин должно быть от 1 до 256.")
		os.Exit(1)
	}

	stores, err := LoadStores(*fileName)
	if err != nil {
		fmt.Fprintln(os.Stderr, "Ошибка загрузки CSV:", err)
		os.Exit(1)
	}

	sequentialStart := time.Now()
	sequential := FindMatchingStoresSequential(stores)
	sequentialTime := time.Since(sequentialStart)

	parallelStart := time.Now()
	parallel := FindMatchingStoresParallel(stores, *threads)
	parallelTime := time.Since(parallelStart)

	fmt.Println("Задание 2. Магазины на одинаковых улицах в разных населённых пунктах")
	fmt.Printf("Файл: %s | Загружено магазинов: %d\n", *fileName, len(stores))
	fmt.Printf("\nПоследовательный поиск (найдено: %d):\n", len(sequential))
	PrintStores(stores, sequential)
	fmt.Printf("Время: %s\n", sequentialTime)
	fmt.Printf("\nПараллельный поиск (горутин: %d, найдено: %d):\n", *threads, len(parallel))
	PrintStores(stores, parallel)
	fmt.Printf("Время: %s\n", parallelTime)

	if len(sequential) != len(parallel) {
		fmt.Fprintln(os.Stderr, "Ошибка: последовательный и параллельный результаты различаются.")
		os.Exit(2)
	}
	for i := range sequential {
		if sequential[i] != parallel[i] {
			fmt.Fprintln(os.Stderr, "Ошибка: последовательный и параллельный результаты различаются.")
			os.Exit(2)
		}
	}
	fmt.Println("\nПроверка: результаты совпадают.")
}
