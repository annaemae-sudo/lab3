package structures

import (
	"io"
)

type Node struct {
	Data string
	Next *Node
}

type IStructure interface {
	Execute(cmd string, tokens []string)
	Print()
	Save(out io.Writer) error
	Load(in io.Reader) error
	GetType() byte
}

// Проверки соответствия интерфейсу на этапе сборки.
var (
	_ IStructure = (*Array)(nil)
	_ IStructure = (*SList)(nil)
	_ IStructure = (*DList)(nil)
	_ IStructure = (*Queue)(nil)
	_ IStructure = (*Stack)(nil)
	_ IStructure = (*CompleteTree)(nil)
	_ IStructure = (*HashMapChaining)(nil)
	_ IStructure = (*HashMapCuckoo)(nil)
	_ IStructure = (*HashTableDynamic)(nil)
)
