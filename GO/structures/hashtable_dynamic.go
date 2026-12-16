package structures

import (
	"fmt"
	"io"
)

type HashTableDynamic struct {
	table    []*SList
	capacity int
	size     int
}

func NewHashTableDynamic() *HashTableDynamic {
	cap := 11
	t := make([]*SList, cap)
	for i := 0; i < cap; i++ {
		t[i] = NewSList()
	}
	return &HashTableDynamic{
		table:    t,
		capacity: cap,
		size:     0,
	}
}

func (h *HashTableDynamic) GetType() byte {
	return 'D'
}

func (h *HashTableDynamic) hashFunc(key string, cap int) int {
	var hash int64 = 0
	for i := 0; i < len(key); i++ {
		hash = (hash*31 + int64(key[i])) % int64(cap)
	}
	if hash < 0 {
		hash += int64(cap)
	}
	return int(hash)
}

func (h *HashTableDynamic) isPrime(n int) bool {
	if n <= 1 {
		return false
	}
	for i := 2; i <= n/i; i++ {
		if n%i == 0 {
			return false
		}
	}
	return true
}

func (h *HashTableDynamic) nextPrime(n int) int {
	if n <= 1 {
		return 2
	}
	prime := n
	for {
		prime++
		if h.isPrime(prime) {
			return prime
		}
	}
}

func (h *HashTableDynamic) rehash() {
	oldCapacity := h.capacity
	oldTable := h.table

	h.capacity = h.nextPrime(h.capacity * 2)
	h.table = make([]*SList, h.capacity)
	for i := 0; i < h.capacity; i++ {
		h.table[i] = NewSList()
	}

	for i := 0; i < oldCapacity; i++ {
		keys := oldTable[i].GetAllKeys()
		for _, key := range keys {
			newIndex := h.hashFunc(key, h.capacity)
			h.table[newIndex].InsertTail(key)
		}
	}
}

func (h *HashTableDynamic) Add(key string) {
	if h.Contains(key) {
		return
	}

	if float64(h.size) >= float64(h.capacity)*0.9 {
		h.rehash()
	}

	index := h.hashFunc(key, h.capacity)
	h.table[index].InsertTail(key)
	h.size++
}

func (h *HashTableDynamic) Remove(key string) {
	index := h.hashFunc(key, h.capacity)
	keys := h.table[index].GetAllKeys()

	for _, k := range keys {
		if k == key {
			h.table[index].Remove(k)
			h.size--
			return
		}
	}
}

func (h *HashTableDynamic) Contains(key string) bool {
	index := h.hashFunc(key, h.capacity)
	keys := h.table[index].GetAllKeys()
	for _, k := range keys {
		if k == key {
			return true
		}
	}
	return false
}

func (h *HashTableDynamic) Print() {
	fmt.Printf("HashTable [size: %d, capacity: %d]: { ", h.size, h.capacity)
	for i := 0; i < h.capacity; i++ {
		keys := h.table[i].GetAllKeys()
		for _, k := range keys {
			fmt.Printf("%s ", k)
		}
	}
	fmt.Println("}")
}

func (h *HashTableDynamic) Execute(cmd string, tokens []string) {
	switch cmd {
	case "DADD":
		if len(tokens) < 3 {
			return
		}
		h.Add(tokens[2])
	case "DDEL":
		if len(tokens) < 3 {
			return
		}
		h.Remove(tokens[2])
	case "DGET":
		if len(tokens) < 3 {
			return
		}
		if h.Contains(tokens[2]) {
			fmt.Println("TRUE")
		} else {
			fmt.Println("FALSE")
		}
	}
}

func (h *HashTableDynamic) Save(out io.Writer) error {
	values := make([]string, 0, h.size)
	for i := 0; i < h.capacity; i++ {
		values = append(values, h.table[i].GetAllKeys()...)
	}
	return writeValues(out, values)
}

func (h *HashTableDynamic) Load(in io.Reader) error {
	var values []string
	if err := readValues(in, &values); err != nil {
		return err
	}
	tmp := NewHashTableDynamic()
	for _, val := range values {
		tmp.Add(val)
	}
	*h = *tmp
	return nil
}

func (h *HashTableDynamic) GetSize() int {
	return h.size
}

func (h *HashTableDynamic) GetCapacity() int {
	return h.capacity
}
