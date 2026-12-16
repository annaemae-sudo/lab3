package structures

import (
	"fmt"
	"io"
	"strconv"
)

type SList struct {
	head *Node
	tail *Node
}

func NewSList() *SList {
	return &SList{head: nil, tail: nil}
}

func (l *SList) InsertHead(val string) {
	newNode := &Node{Data: val, Next: l.head}
	l.head = newNode
	if l.tail == nil {
		l.tail = newNode
	}
}

func (l *SList) InsertTail(val string) {
	newNode := &Node{Data: val, Next: nil}
	if l.tail != nil {
		l.tail.Next = newNode
	} else {
		l.head = newNode
	}
	l.tail = newNode
}

func (l *SList) InsertAfter(target, val string) {
	current := l.head
	for current != nil && current.Data != target {
		current = current.Next
	}
	if current != nil {
		newNode := &Node{Data: val, Next: current.Next}
		current.Next = newNode
		if current == l.tail {
			l.tail = newNode
		}
	}
}

func (l *SList) InsertBefore(target, val string) {
	if l.head == nil {
		return
	}

	if l.head.Data == target {
		l.InsertHead(val)
		return
	}

	current := l.head
	for current.Next != nil && current.Next.Data != target {
		current = current.Next
	}
	if current.Next != nil {
		newNode := &Node{Data: val, Next: current.Next}
		current.Next = newNode
	}
}

func (l *SList) Remove(val string) {
	if l.head == nil {
		return
	}

	if l.head.Data == val {
		l.head = l.head.Next
		if l.head == nil {
			l.tail = nil
		}
		return
	}

	current := l.head
	for current.Next != nil && current.Next.Data != val {
		current = current.Next
	}

	if current.Next != nil {
		temp := current.Next
		current.Next = temp.Next
		if temp == l.tail {
			l.tail = current
		}
	}
}

func (l *SList) Print() {
	current := l.head
	fmt.Print("SList: ")
	for current != nil {
		fmt.Print(current.Data, " -> ")
		current = current.Next
	}
	fmt.Println("nil")
}

func (l *SList) RemoveAfter(target string) {
	if l.head == nil {
		return
	}

	current := l.head
	for current != nil && current.Data != target {
		current = current.Next
	}

	if current != nil && current.Next != nil {
		temp := current.Next
		current.Next = temp.Next

		if temp == l.tail {
			l.tail = current
		}
	}
}

func (l *SList) RemoveBefore(target string) {
	if l.head == nil || l.head.Next == nil {
		return
	}

	if l.head.Next.Data == target {
		l.head = l.head.Next
		return
	}

	current := l.head
	for current.Next != nil && current.Next.Next != nil {
		if current.Next.Next.Data == target {
			temp := current.Next
			current.Next = temp.Next
			return
		}
		current = current.Next
	}
}

func (l *SList) Execute(cmd string, tokens []string) {
	if cmd == "FPUSH" {
		if len(tokens) < 4 {
			fmt.Println("FPUSH: missing args")
			return
		}
		mode := tokens[2]
		val := tokens[3]
		if mode == "HEAD" {
			l.InsertHead(val)
		} else if mode == "TAIL" {
			l.InsertTail(val)
		} else if mode == "AFTER" && len(tokens) >= 5 {
			l.InsertAfter(val, tokens[4])
		} else if mode == "BEFORE" && len(tokens) >= 5 {
			l.InsertBefore(val, tokens[4])
		}
	} else if cmd == "FDEL" {
		if len(tokens) < 3 {
			fmt.Println("FDEL: missing value")
			return
		}

		if len(tokens) >= 4 {
			mode := tokens[2]
			target := tokens[3]

			if mode == "AFTER" {
				l.RemoveAfter(target)
			} else if mode == "BEFORE" {
				l.RemoveBefore(target)
			} else {
				l.Remove(tokens[2])
			}
		} else {
			l.Remove(tokens[2])
		}
	} else if cmd == "FGET" {
		if len(tokens) < 3 {
			fmt.Println("FGET: missing index")
			return
		}
		if idx, err := strconv.Atoi(tokens[2]); err == nil {
			fmt.Println(l.Get(idx))
		}
	}
}

func (l *SList) GetType() byte {
	return 'F'
}

func (l *SList) Save(out io.Writer) error {
	values := make([]string, 0)
	for cur := l.head; cur != nil; cur = cur.Next {
		values = append(values, cur.Data)
	}
	return writeValues(out, values)
}

func (l *SList) Load(in io.Reader) error {
	var values []string
	if err := readValues(in, &values); err != nil {
		return err
	}
	tmp := NewSList()
	for _, val := range values {
		tmp.InsertTail(val)
	}
	*l = *tmp
	return nil
}

func (l *SList) GetAllKeys() []string {
	var result []string
	current := l.head
	for current != nil {
		result = append(result, current.Data)
		current = current.Next
	}
	return result
}

// Get возвращает значение по индексу.
func (l *SList) Get(idx int) string {
	if idx < 0 {
		return "ERROR"
	}
	cur := l.head
	for cur != nil && idx > 0 {
		cur = cur.Next
		idx--
	}
	if cur == nil {
		return "ERROR"
	}
	return cur.Data
}

// Contains проверяет наличие значения.
func (l *SList) Contains(val string) bool {
	for cur := l.head; cur != nil; cur = cur.Next {
		if cur.Data == val {
			return true
		}
	}
	return false
}
