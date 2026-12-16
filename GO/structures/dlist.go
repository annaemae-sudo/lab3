package structures

import (
	"fmt"
	"io"
	"strconv"
)

type DNode struct {
	Data string
	Prev *DNode
	Next *DNode
}

type DList struct {
	head *DNode
	tail *DNode
}

func NewDList() *DList {
	return &DList{}
}

func (d *DList) InsertHead(val string) {
	newNode := &DNode{Data: val, Prev: nil, Next: d.head}
	if d.head != nil {
		d.head.Prev = newNode
	} else {
		d.tail = newNode
	}
	d.head = newNode
}

func (d *DList) InsertTail(val string) {
	newNode := &DNode{Data: val, Prev: d.tail, Next: nil}
	if d.tail != nil {
		d.tail.Next = newNode
	} else {
		d.head = newNode
	}
	d.tail = newNode
}

func (d *DList) InsertAfter(target, val string) {
	current := d.head
	for current != nil && current.Data != target {
		current = current.Next
	}
	if current != nil {
		newNode := &DNode{Data: val, Prev: current, Next: current.Next}
		if current.Next != nil {
			current.Next.Prev = newNode
		} else {
			d.tail = newNode
		}
		current.Next = newNode
	}
}

func (d *DList) InsertBefore(target, val string) {
	current := d.head
	for current != nil && current.Data != target {
		current = current.Next
	}
	if current != nil {
		newNode := &DNode{Data: val, Prev: current.Prev, Next: current}
		if current.Prev != nil {
			current.Prev.Next = newNode
		} else {
			d.head = newNode
		}
		current.Prev = newNode
	}
}

func (d *DList) Remove(val string) {
	current := d.head
	for current != nil && current.Data != val {
		current = current.Next
	}
	if current != nil {
		if current.Prev != nil {
			current.Prev.Next = current.Next
		} else {
			d.head = current.Next
		}
		if current.Next != nil {
			current.Next.Prev = current.Prev
		} else {
			d.tail = current.Prev
		}
	}
}

func (d *DList) RemoveAfter(target string) {
	if d.head == nil {
		return
	}
	current := d.head
	for current != nil && current.Data != target {
		current = current.Next
	}
	if current != nil && current.Next != nil {
		temp := current.Next
		current.Next = temp.Next
		if temp.Next != nil {
			temp.Next.Prev = current
		} else {
			d.tail = current
		}
	}
}

func (d *DList) RemoveBefore(target string) {
	if d.head == nil {
		return
	}
	current := d.head
	for current != nil && current.Data != target {
		current = current.Next
	}
	if current != nil && current.Prev != nil {
		temp := current.Prev
		current.Prev = temp.Prev
		if temp.Prev != nil {
			temp.Prev.Next = current
		} else {
			d.head = current
		}
	}
}

func (d *DList) Print() {
	current := d.head
	fmt.Print("DList: ")
	for current != nil {
		fmt.Printf("%s <-> ", current.Data)
		current = current.Next
	}
	fmt.Println("nullptr")
}

func (d *DList) Execute(cmd string, tokens []string) {
	switch cmd {
	case "LPUSH":
		if len(tokens) < 4 {
			fmt.Println("LPUSH: missing args")
			return
		}
		mode := tokens[2]
		val := tokens[3]
		switch mode {
		case "HEAD":
			d.InsertHead(val)
		case "TAIL":
			d.InsertTail(val)
		case "AFTER":
			if len(tokens) >= 5 {
				d.InsertAfter(val, tokens[4])
			}
		case "BEFORE":
			if len(tokens) >= 5 {
				d.InsertBefore(val, tokens[4])
			}
		}
	case "LDEL":
		if len(tokens) < 3 {
			fmt.Println("LDEL: missing value")
			return
		}
		if len(tokens) >= 4 {
			mode := tokens[2]
			val := tokens[3]
			switch mode {
			case "AFTER":
				d.RemoveAfter(val)
			case "BEFORE":
				d.RemoveBefore(val)
			default:
				d.Remove(tokens[2])
			}
		} else {
			d.Remove(tokens[2])
		}
	case "LGET":
		if len(tokens) < 3 {
			fmt.Println("LGET: missing index")
			return
		}
		if idx, err := strconv.Atoi(tokens[2]); err == nil {
			fmt.Println(d.Get(idx))
		}
	}
}

func (d *DList) GetType() byte {
	return 'L'
}

func (d *DList) Save(out io.Writer) error {
	values := make([]string, 0)
	for cur := d.head; cur != nil; cur = cur.Next {
		values = append(values, cur.Data)
	}
	return writeValues(out, values)
}

func (d *DList) Load(in io.Reader) error {
	var values []string
	if err := readValues(in, &values); err != nil {
		return err
	}
	tmp := NewDList()
	for _, val := range values {
		tmp.InsertTail(val)
	}
	*d = *tmp
	return nil
}

func (d *DList) GetTail() string {
	if d.tail != nil {
		return d.tail.Data
	}
	return ""
}

func (d *DList) Clear() {
	d.head = nil
	d.tail = nil
}

// Get возвращает значение по индексу.
func (d *DList) Get(idx int) string {
	if idx < 0 {
		return "ERROR"
	}
	cur := d.head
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
func (d *DList) Contains(val string) bool {
	for cur := d.head; cur != nil; cur = cur.Next {
		if cur.Data == val {
			return true
		}
	}
	return false
}
