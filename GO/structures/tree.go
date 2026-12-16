package structures

import (
	"fmt"
	"io"
	"strconv"
)

// CompleteTree — дерево из индивидуального задания ЛР1.
// Узлы заполняются по уровням слева направо, а не по значению ключа.
type TNode struct {
	Data  int
	Left  *TNode
	Right *TNode
}

type CompleteTree struct {
	root      *TNode
	nodeCount int
}

func NewCompleteTree() *CompleteTree {
	return &CompleteTree{}
}

// Вставка по двоичному представлению номера узла, как в версии C++.
func (t *CompleteTree) Insert(val int) {
	newNode := &TNode{Data: val}
	t.nodeCount++
	if t.root == nil {
		t.root = newNode
		return
	}
	target := t.nodeCount
	var bits []int
	for target > 1 {
		bits = append(bits, target%2)
		target /= 2
	}
	current := t.root
	for i := len(bits) - 1; i > 0; i-- {
		if bits[i] == 0 {
			current = current.Left
		} else {
			current = current.Right
		}
	}
	if bits[0] == 0 {
		current.Left = newNode
	} else {
		current.Right = newNode
	}
}

func searchRec(node *TNode, val int) bool {
	if node == nil {
		return false
	}
	return node.Data == val || searchRec(node.Left, val) || searchRec(node.Right, val)
}

func (t *CompleteTree) Search(val int) bool {
	return searchRec(t.root, val)
}

func isCompleteRec(node *TNode, index, total int) bool {
	if node == nil {
		return true
	}
	if index >= total {
		return false
	}
	return isCompleteRec(node.Left, index*2+1, total) &&
		isCompleteRec(node.Right, index*2+2, total)
}

func (t *CompleteTree) IsComplete() bool {
	return isCompleteRec(t.root, 0, t.nodeCount)
}

func (t *CompleteTree) Length() int {
	return t.nodeCount
}

func (t *CompleteTree) Check() {
	if t.IsComplete() {
		fmt.Println("TRUE")
	} else {
		fmt.Println("FALSE")
	}
}

// Values возвращает данные по уровням. Очередь реализована срезом указателей.
func (t *CompleteTree) Values() []int {
	values := make([]int, 0, t.nodeCount)
	if t.root == nil {
		return values
	}
	q := []*TNode{t.root}
	for len(q) > 0 {
		cur := q[0]
		q = q[1:]
		values = append(values, cur.Data)
		if cur.Left != nil {
			q = append(q, cur.Left)
		}
		if cur.Right != nil {
			q = append(q, cur.Right)
		}
	}
	return values
}

func (t *CompleteTree) Print() {
	fmt.Print("Tree (levels): ")
	for _, val := range t.Values() {
		fmt.Print(val, " ")
	}
	fmt.Println()
}

func (t *CompleteTree) PrintSnake() {
	if t.root == nil {
		fmt.Println()
		return
	}
	q := []*TNode{t.root}
	leftToRight := true
	for len(q) > 0 {
		count := len(q)
		level := make([]int, 0, count)
		for i := 0; i < count; i++ {
			cur := q[0]
			q = q[1:]
			level = append(level, cur.Data)
			if cur.Left != nil {
				q = append(q, cur.Left)
			}
			if cur.Right != nil {
				q = append(q, cur.Right)
			}
		}
		for i := 0; i < len(level); i++ {
			idx := i
			if !leftToRight {
				idx = len(level) - 1 - i
			}
			fmt.Print(level[idx])
			if i+1 < len(level) {
				fmt.Print(" - ")
			}
		}
		fmt.Println()
		leftToRight = !leftToRight
	}
}

func (t *CompleteTree) Execute(cmd string, tokens []string) {
	switch cmd {
	case "TINSERT":
		if len(tokens) < 3 {
			fmt.Println("TINSERT: missing value")
			return
		}
		if val, err := strconv.Atoi(tokens[2]); err == nil {
			t.Insert(val)
			fmt.Println("Inserted", val)
		}
	case "TGET":
		if len(tokens) < 3 {
			fmt.Println("TGET: missing value")
			return
		}
		if val, err := strconv.Atoi(tokens[2]); err == nil {
			if t.Search(val) {
				fmt.Println("TRUE")
			} else {
				fmt.Println("FALSE")
			}
		}
	case "TCHECK":
		t.Check()
	case "TSNAKE":
		t.PrintSnake()
	}
}

func (t *CompleteTree) Save(out io.Writer) error {
	return writeValues(out, t.Values())
}

func (t *CompleteTree) Load(in io.Reader) error {
	var values []int
	if err := readValues(in, &values); err != nil {
		return err
	}
	tmp := NewCompleteTree()
	for _, val := range values {
		tmp.Insert(val)
	}
	*t = *tmp
	return nil
}

func (t *CompleteTree) GetType() byte {
	return 'T'
}
