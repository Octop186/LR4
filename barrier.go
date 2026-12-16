package main

import "sync"


type Barrier struct {
	mu         sync.Mutex
	changed    *sync.Cond
	parties    int
	waiting    int
	generation uint64
}

func NewBarrier(parties int) *Barrier {
	if parties < 1 {
		panic("число участников барьера должно быть положительным")
	}
	b := &Barrier{parties: parties}
	b.changed = sync.NewCond(&b.mu)
	return b
}

func (b *Barrier) Wait() {
	b.mu.Lock()
	currentGeneration := b.generation
	b.waiting++
	if b.waiting == b.parties {
		b.waiting = 0
		b.generation++
		b.changed.Broadcast()
		b.mu.Unlock()
		return
	}
	for currentGeneration == b.generation {
		b.changed.Wait()
	}
	b.mu.Unlock()
}
