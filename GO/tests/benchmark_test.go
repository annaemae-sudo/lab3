package tests

import (
	"fmt"
	"lab3/structures"
	"strconv"
	"testing"
)

// Одна итерация benchmark — серия из n вставок в новую структуру.
// ns/op — время серии; ns/insert — среднее время на вставку.
func BenchmarkInsert(b *testing.B) {
	cases := []struct {
		name string
		new  func() func(string, int)
	}{
		{"Array", func() func(string, int) {
			a := structures.NewArray()
			return func(k string, _ int) { a.InsertEnd(k) }
		}},
		{"SList", func() func(string, int) {
			a := structures.NewSList()
			return func(k string, _ int) { a.InsertTail(k) }
		}},
		{"DList", func() func(string, int) {
			a := structures.NewDList()
			return func(k string, _ int) { a.InsertTail(k) }
		}},
		{"Queue", func() func(string, int) {
			a := structures.NewQueue()
			return func(k string, _ int) { a.Insert(k) }
		}},
		{"Stack", func() func(string, int) {
			a := structures.NewStack()
			return func(k string, _ int) { a.Insert(k) }
		}},
		{"CompleteTree", func() func(string, int) {
			a := structures.NewCompleteTree()
			return func(_ string, i int) { a.Insert(i) }
		}},
		{"HashMapChaining", func() func(string, int) {
			a := structures.NewHashMapChaining()
			return func(k string, _ int) { a.Put(k, k) }
		}},
		{"HashMapCuckoo", func() func(string, int) {
			a := structures.NewHashMapCuckoo()
			return func(k string, _ int) { a.Put(k, k) }
		}},
		{"HashTableDynamic", func() func(string, int) {
			a := structures.NewHashTableDynamic()
			return func(k string, _ int) { a.Add(k) }
		}},
	}
	for _, c := range cases {
		for _, n := range []int{1000, 10000, 100000} {
			b.Run(fmt.Sprintf("%s/%d", c.name, n), func(b *testing.B) {
				keys := make([]string, n)
				for i := 0; i < n; i++ {
					keys[i] = strconv.Itoa(i)
				}
				b.ReportAllocs()
				b.ResetTimer()
				for run := 0; run < b.N; run++ {
					insert := c.new()
					for i, key := range keys {
						insert(key, i)
					}
				}
				b.StopTimer()
				b.ReportMetric(float64(b.Elapsed().Nanoseconds())/float64(b.N*n), "ns/insert")
			})
		}
	}
}
