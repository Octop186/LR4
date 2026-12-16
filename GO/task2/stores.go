package main

import (
	"encoding/csv"
	"fmt"
	"io"
	"os"
	"strings"
	"sync"
)

type Store struct {
	Locality string
	Street   string
	House    string
	ID       string
}

func LoadStores(fileName string) ([]Store, error) {
	file, err := os.Open(fileName)
	if err != nil {
		return nil, fmt.Errorf("не удалось открыть %q: %w", fileName, err)
	}
	defer file.Close()

	reader := csv.NewReader(file)
	reader.Comma = ';'
	reader.TrimLeadingSpace = true
	reader.FieldsPerRecord = 4

	header, err := reader.Read()
	if err != nil {
		return nil, fmt.Errorf("не удалось прочитать заголовок CSV: %w", err)
	}
	if len(header) != 4 || strings.TrimSpace(strings.ToLower(header[0])) != "locality" {
		return nil, fmt.Errorf("ожидался заголовок locality;street;house;id")
	}

	var stores []Store
	lineNumber := 1
	for {
		record, readErr := reader.Read()
		if readErr != nil {
			if readErr == io.EOF {
				break
			}
			return nil, fmt.Errorf("ошибка CSV около строки %d: %w", lineNumber+1, readErr)
		}
		lineNumber++
		for i := range record {
			record[i] = strings.TrimSpace(record[i])
		}
		for i, value := range record {
			if value == "" {
				return nil, fmt.Errorf("пустое поле %d в строке %d", i+1, lineNumber)
			}
		}
		stores = append(stores, Store{Locality: record[0], Street: record[1], House: record[2], ID: record[3]})
	}
	if len(stores) == 0 {
		return nil, fmt.Errorf("CSV не содержит записей")
	}
	return stores, nil
}

func storeHasMatch(stores []Store, index int) bool {
	for j := range stores {
		if j != index && stores[index].Street == stores[j].Street && stores[index].Locality != stores[j].Locality {
			return true
		}
	}
	return false
}

func FindMatchingStoresSequential(stores []Store) []int {
	result := make([]int, 0)
	for i := range stores {
		if storeHasMatch(stores, i) {
			result = append(result, i)
		}
	}
	return result
}

func FindMatchingStoresParallel(stores []Store, threadCount int) []int {
	if len(stores) == 0 {
		return nil
	}
	if threadCount < 1 {
		threadCount = 1
	}
	if threadCount > len(stores) {
		threadCount = len(stores)
	}

	partial := make([][]int, threadCount)
	block := len(stores) / threadCount
	remainder := len(stores) % threadCount
	var wg sync.WaitGroup
	wg.Add(threadCount)
	begin := 0

	for worker := 0; worker < threadCount; worker++ {
		end := begin + block
		if worker < remainder {
			end++
		}
		go func(worker, start, end int) {
			defer wg.Done()
			local := make([]int, 0)
			for index := start; index < end; index++ {
				if storeHasMatch(stores, index) {
					local = append(local, index)
				}
			}
			partial[worker] = local
		}(worker, begin, end)
		begin = end
	}
	wg.Wait()

	result := make([]int, 0)
	for _, local := range partial {
		result = append(result, local...)
	}
	return result
}

func PrintStores(stores []Store, indexes []int) {
	if len(indexes) == 0 {
		fmt.Println("Подходящих магазинов не найдено.")
		return
	}
	for _, index := range indexes {
		store := stores[index]
		fmt.Printf("ID: %s | Населённый пункт: %s | Улица: %s | Дом: %s\n",
			store.ID, store.Locality, store.Street, store.House)
	}
}
