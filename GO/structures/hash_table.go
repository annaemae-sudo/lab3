package structures

import (
	"fmt"
	"hash/fnv"
	"io"
	"strconv"
	"strings"
)

// Сохраняем исходную хеш-функцию FNV-1a из ЛР2.
func stdStringHash(s string) uint64 {
	h := fnv.New64a()
	_, _ = h.Write([]byte(s))
	return h.Sum64()
}

type hashPair struct {
	Key   string `json:"key"`
	Value string `json:"value"`
}

// Префикс длины позволяет хранить ключи, в том числе содержащие ":".
func pack(key, value string) string {
	return strconv.Itoa(len(key)) + ":" + key + value
}

func unpack(item string) (string, string) {
	pos := strings.IndexByte(item, ':')
	length, _ := strconv.Atoi(item[:pos])
	return item[pos+1 : pos+1+length], item[pos+1+length:]
}

type HashMapChaining struct {
	capacity int
	size     int
	buckets  []*SList
}

func NewHashMapChaining(capacity ...int) *HashMapChaining {
	c := 1000
	if len(capacity) > 0 && capacity[0] > 0 {
		c = capacity[0]
	}
	b := make([]*SList, c)
	for i := 0; i < c; i++ {
		b[i] = NewSList()
	}
	return &HashMapChaining{
		capacity: c,
		size:     0,
		buckets:  b,
	}
}

func (h *HashMapChaining) hashFunc(key string) int {
	return int(stdStringHash(key) % uint64(h.capacity))
}

func (h *HashMapChaining) Put(key, value string) {
	idx := h.hashFunc(key)
	items := h.buckets[idx].GetAllKeys()
	for _, item := range items {
		k, _ := unpack(item)
		if k == key {
			h.buckets[idx].Remove(item)
			h.buckets[idx].InsertTail(pack(key, value))
			return
		}
	}
	h.buckets[idx].InsertTail(pack(key, value))
	h.size++
}

func (h *HashMapChaining) Get(key string) (string, bool) {
	idx := h.hashFunc(key)
	for _, item := range h.buckets[idx].GetAllKeys() {
		k, v := unpack(item)
		if k == key {
			return v, true
		}
	}
	return "", false
}

func (h *HashMapChaining) Remove(key string) bool {
	idx := h.hashFunc(key)
	for _, item := range h.buckets[idx].GetAllKeys() {
		k, _ := unpack(item)
		if k == key {
			h.buckets[idx].Remove(item)
			h.size--
			return true
		}
	}
	return false
}

func (h *HashMapChaining) Contains(key string) bool {
	_, ok := h.Get(key)
	return ok
}

func (h *HashMapChaining) GetSize() int {
	return h.size
}

func (h *HashMapChaining) Clear() {
	h.buckets = make([]*SList, h.capacity)
	for i := 0; i < h.capacity; i++ {
		h.buckets[i] = NewSList()
	}
	h.size = 0
}

func (h *HashMapChaining) GetAllKeys() []string {
	var keys []string
	for i := 0; i < h.capacity; i++ {
		for _, item := range h.buckets[i].GetAllKeys() {
			k, _ := unpack(item)
			keys = append(keys, k)
		}
	}
	return keys
}

func (h *HashMapChaining) Save(out io.Writer) error {
	pairs := make([]hashPair, 0, h.size)
	for i := 0; i < h.capacity; i++ {
		for _, item := range h.buckets[i].GetAllKeys() {
			k, v := unpack(item)
			pairs = append(pairs, hashPair{Key: k, Value: v})
		}
	}
	return writeValues(out, pairs)
}

func (h *HashMapChaining) Load(in io.Reader) error {
	var pairs []hashPair
	if err := readValues(in, &pairs); err != nil {
		return err
	}
	tmp := NewHashMapChaining(h.capacity)
	for _, pair := range pairs {
		tmp.Put(pair.Key, pair.Value)
	}
	*h = *tmp
	return nil
}

func (h *HashMapChaining) Print() {
	fmt.Print("HashMapChaining: ")
	for _, key := range h.GetAllKeys() {
		value, _ := h.Get(key)
		fmt.Printf("%s=%s ", key, value)
	}
	fmt.Println()
}

func (h *HashMapChaining) Execute(cmd string, tokens []string) {
	switch cmd {
	case "H1_SET":
		if len(tokens) >= 4 {
			h.Put(tokens[2], tokens[3])
		}
	case "H1_GET":
		if len(tokens) >= 3 {
			if val, ok := h.Get(tokens[2]); ok {
				fmt.Println(val)
			} else {
				fmt.Println("NOT_FOUND")
			}
		}
	case "H1_DEL":
		if len(tokens) >= 3 {
			if h.Remove(tokens[2]) {
				fmt.Println("TRUE")
			} else {
				fmt.Println("FALSE")
			}
		}
	case "H1_CLEAR":
		h.Clear()
	}
}

func (h *HashMapChaining) GetType() byte {
	return 'H'
}

// HashMapCuckoo — две таблицы и вытеснение занятых элементов.
// В отличие от ЛР2, циклическое вытеснение не очищает таблицу.
type CuckooEntry struct {
	key   string
	value string
	used  bool
}

type HashMapCuckoo struct {
	capacity int
	size     int
	table1   []CuckooEntry
	table2   []CuckooEntry
	overflow []CuckooEntry
}

func NewHashMapCuckoo(capacity ...int) *HashMapCuckoo {
	c := 1000
	if len(capacity) > 0 && capacity[0] > 0 {
		c = capacity[0]
	}
	return &HashMapCuckoo{
		capacity: c,
		table1:   make([]CuckooEntry, c),
		table2:   make([]CuckooEntry, c),
	}
}

func (h *HashMapCuckoo) hash1(key string) int {
	return int(stdStringHash(key) % uint64(h.capacity))
}

func (h *HashMapCuckoo) hash2(key string) int {
	return int((stdStringHash(key)/uint64(h.capacity) + 1) % uint64(h.capacity))
}

func (h *HashMapCuckoo) place(entry CuckooEntry) {
	for loop := 0; loop < 64; loop++ {
		i1 := h.hash1(entry.key)
		if !h.table1[i1].used {
			h.table1[i1] = entry
			return
		}
		entry, h.table1[i1] = h.table1[i1], entry

		i2 := h.hash2(entry.key)
		if !h.table2[i2].used {
			h.table2[i2] = entry
			return
		}
		entry, h.table2[i2] = h.table2[i2], entry
	}
	// Оставшаяся после цикла вытеснений запись сохраняется в резерве.
	h.overflow = append(h.overflow, entry)
}

func (h *HashMapCuckoo) entries() []CuckooEntry {
	result := make([]CuckooEntry, 0, h.size)
	for _, entry := range h.table1 {
		if entry.used {
			result = append(result, entry)
		}
	}
	for _, entry := range h.table2 {
		if entry.used {
			result = append(result, entry)
		}
	}
	return append(result, h.overflow...)
}

func (h *HashMapCuckoo) rehash() {
	old := h.entries()
	h.capacity *= 2
	h.table1 = make([]CuckooEntry, h.capacity)
	h.table2 = make([]CuckooEntry, h.capacity)
	h.overflow = nil
	for _, entry := range old {
		h.place(entry)
	}
}

func (h *HashMapCuckoo) Put(key, value string) {
	if h.Contains(key) {
		h.Remove(key)
	}
	if float64(h.size) >= float64(h.capacity)*0.9 {
		h.rehash()
	}
	h.place(CuckooEntry{key: key, value: value, used: true})
	h.size++
}

func (h *HashMapCuckoo) Get(key string) (string, bool) {
	i1 := h.hash1(key)
	if h.table1[i1].used && h.table1[i1].key == key {
		return h.table1[i1].value, true
	}
	i2 := h.hash2(key)
	if h.table2[i2].used && h.table2[i2].key == key {
		return h.table2[i2].value, true
	}
	for _, entry := range h.overflow {
		if entry.key == key {
			return entry.value, true
		}
	}
	return "", false
}

func (h *HashMapCuckoo) Remove(key string) bool {
	i1 := h.hash1(key)
	if h.table1[i1].used && h.table1[i1].key == key {
		h.table1[i1] = CuckooEntry{}
		h.size--
		return true
	}
	i2 := h.hash2(key)
	if h.table2[i2].used && h.table2[i2].key == key {
		h.table2[i2] = CuckooEntry{}
		h.size--
		return true
	}
	for i, entry := range h.overflow {
		if entry.key == key {
			copy(h.overflow[i:], h.overflow[i+1:])
			h.overflow[len(h.overflow)-1] = CuckooEntry{}
			h.overflow = h.overflow[:len(h.overflow)-1]
			h.size--
			return true
		}
	}
	return false
}

func (h *HashMapCuckoo) Contains(key string) bool {
	_, ok := h.Get(key)
	return ok
}

func (h *HashMapCuckoo) GetSize() int {
	return h.size
}

func (h *HashMapCuckoo) GetCapacity() int {
	return h.capacity
}

func (h *HashMapCuckoo) Clear() {
	h.table1 = make([]CuckooEntry, h.capacity)
	h.table2 = make([]CuckooEntry, h.capacity)
	h.overflow = nil
	h.size = 0
}

func (h *HashMapCuckoo) Save(out io.Writer) error {
	pairs := make([]hashPair, 0, h.size)
	for _, entry := range h.entries() {
		pairs = append(pairs, hashPair{Key: entry.key, Value: entry.value})
	}
	return writeValues(out, pairs)
}

func (h *HashMapCuckoo) Load(in io.Reader) error {
	var pairs []hashPair
	if err := readValues(in, &pairs); err != nil {
		return err
	}
	tmp := NewHashMapCuckoo(h.capacity)
	for _, pair := range pairs {
		tmp.Put(pair.Key, pair.Value)
	}
	*h = *tmp
	return nil
}

func (h *HashMapCuckoo) Print() {
	fmt.Print("HashMapCuckoo: ")
	for _, entry := range h.entries() {
		fmt.Printf("%s=%s ", entry.key, entry.value)
	}
	fmt.Println()
}

func (h *HashMapCuckoo) Execute(cmd string, tokens []string) {
	switch cmd {
	case "H2_SET":
		if len(tokens) >= 4 {
			h.Put(tokens[2], tokens[3])
		}
	case "H2_GET":
		if len(tokens) >= 3 {
			if val, ok := h.Get(tokens[2]); ok {
				fmt.Println(val)
			} else {
				fmt.Println("NOT_FOUND")
			}
		}
	case "H2_DEL":
		if len(tokens) >= 3 {
			if h.Remove(tokens[2]) {
				fmt.Println("TRUE")
			} else {
				fmt.Println("FALSE")
			}
		}
	case "H2_CLEAR":
		h.Clear()
	}
}

func (h *HashMapCuckoo) GetType() byte {
	return 'C'
}
