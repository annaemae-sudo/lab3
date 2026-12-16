package structures

import (
	"fmt"
	"io"
	"strconv"
)

type Array struct {
	data     []string
	size     int
	capacity int
}

func NewArray() *Array {
	return &Array{
		data:     nil,
		size:     0,
		capacity: 0,
	}
}

func (a *Array) resize(newCap int) {
	newData := make([]string, newCap)
	for i := 0; i < a.size; i++ {
		newData[i] = a.data[i]
	}
	a.data = newData
	a.capacity = newCap
}

func (a *Array) InsertEnd(val string) {
	if a.size == a.capacity {
		newCap := 1
		if a.capacity > 0 {
			newCap = a.capacity * 2
		}
		a.resize(newCap)
	}
	a.data[a.size] = val
	a.size++
}

func (a *Array) InsertAt(idx int, val string) {
	if idx < 0 || idx > a.size {
		fmt.Println("Index out of range")
		return
	}
	if a.size == a.capacity {
		newCap := 1
		if a.capacity > 0 {
			newCap = a.capacity * 2
		}
		a.resize(newCap)
	}
	for i := a.size; i > idx; i-- {
		a.data[i] = a.data[i-1]
	}
	a.data[idx] = val
	a.size++
}

func (a *Array) RemoveAt(idx int) {
	if idx < 0 || idx >= a.size {
		fmt.Println("Index out of range")
		return
	}
	for i := idx; i < a.size-1; i++ {
		a.data[i] = a.data[i+1]
	}
	a.size--
	a.data[a.size] = ""
}

func (a *Array) Get(idx int) string {
	if idx < 0 || idx >= a.size {
		return "ERROR"
	}
	return a.data[idx]
}

func (a *Array) Set(idx int, val string) {
	if idx < 0 || idx >= a.size {
		fmt.Println("Index out of range")
		return
	}
	a.data[idx] = val
}

func (a *Array) Length() int {
	return a.size
}

func (a *Array) Print() {
	fmt.Printf("Array[%d]: ", a.size)
	for i := 0; i < a.size; i++ {
		fmt.Print(a.data[i], " ")
	}
	fmt.Println()
}

func (a *Array) Execute(cmd string, tokens []string) {
	switch cmd {
	case "MPUSH":
		if len(tokens) == 3 {
			a.InsertEnd(tokens[2])
		} else if len(tokens) == 4 {
			idx, err := strconv.Atoi(tokens[2])
			if err == nil {
				a.InsertAt(idx, tokens[3])
			}
		}
	case "MDEL":
		if len(tokens) < 3 {
			fmt.Println("MDEL: missing index")
			return
		}
		idx, err := strconv.Atoi(tokens[2])
		if err == nil {
			a.RemoveAt(idx)
		}
	case "MGET":
		if len(tokens) < 3 {
			fmt.Println("MGET: missing index")
			return
		}
		idx, err := strconv.Atoi(tokens[2])
		if err == nil {
			fmt.Println(a.Get(idx))
		}
	case "MSET":
		if len(tokens) < 4 {
			fmt.Println("MSET: missing args")
			return
		}
		idx, err := strconv.Atoi(tokens[2])
		if err == nil {
			a.Set(idx, tokens[3])
		}
	case "MLEN":
		fmt.Println(a.Length())
	}
}

func (a *Array) GetType() byte {
	return 'M'
}

func (a *Array) Save(out io.Writer) error {
	return writeValues(out, a.data[:a.size])
}

func (a *Array) Load(in io.Reader) error {
	var values []string
	if err := readValues(in, &values); err != nil {
		return err
	}
	tmp := NewArray()
	for _, val := range values {
		tmp.InsertEnd(val)
	}
	*a = *tmp
	return nil
}
