package structures

import (
	"fmt"
	"io"
)

type Queue struct {
	head *Node
	tail *Node
}

func NewQueue() *Queue {
	return &Queue{}
}

func (q *Queue) Insert(val string) {
	newNode := &Node{Data: val}
	if q.tail != nil {
		q.tail.Next = newNode
	} else {
		q.head = newNode
	}
	q.tail = newNode
}

func (q *Queue) Remove() string {
	if q.head == nil {
		return "EMPTY"
	}
	val := q.head.Data
	q.head = q.head.Next
	if q.head == nil {
		q.tail = nil
	}
	return val
}

func (q *Queue) Print() {
	current := q.head
	fmt.Print("Queue (front -> back): ")
	for current != nil {
		fmt.Print(current.Data, " ")
		current = current.Next
	}
	fmt.Println()
}

func (q *Queue) Execute(cmd string, tokens []string) {
	if cmd == "QPUSH" {
		if len(tokens) < 3 {
			fmt.Println("QPUSH: missing value")
			return
		}
		q.Insert(tokens[2])
	} else if cmd == "QPOP" {
		fmt.Println(q.Remove())
	}
}

func (q *Queue) GetType() byte {
	return 'Q'
}

func (q *Queue) Save(out io.Writer) error {
	values := make([]string, 0)
	for cur := q.head; cur != nil; cur = cur.Next {
		values = append(values, cur.Data)
	}
	return writeValues(out, values)
}

func (q *Queue) Load(in io.Reader) error {
	var values []string
	if err := readValues(in, &values); err != nil {
		return err
	}
	tmp := NewQueue()
	for _, val := range values {
		tmp.Insert(val)
	}
	*q = *tmp
	return nil
}
