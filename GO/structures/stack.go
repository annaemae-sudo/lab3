package structures

import (
	"fmt"
	"io"
)

type Stack struct {
	head *Node
}

func NewStack() *Stack {
	return &Stack{head: nil}
}

func (s *Stack) Insert(val string) {
	s.head = &Node{Data: val, Next: s.head}
}

func (s *Stack) Remove() string {
	if s.head == nil {
		return "EMPTY"
	}
	val := s.head.Data
	s.head = s.head.Next
	return val
}

func (s *Stack) Print() {
	current := s.head
	fmt.Print("Stack (top -> bottom): ")
	for current != nil {
		fmt.Print(current.Data, " ")
		current = current.Next
	}
	fmt.Println()
}

func (s *Stack) Execute(cmd string, tokens []string) {
	if cmd == "SPUSH" {
		if len(tokens) < 3 {
			fmt.Println("SPUSH: missing value")
			return
		}
		s.Insert(tokens[2])
	} else if cmd == "SPOP" {
		fmt.Println(s.Remove())
	}
}

func (s *Stack) Save(out io.Writer) error {
	values := make([]string, 0)
	for cur := s.head; cur != nil; cur = cur.Next {
		values = append(values, cur.Data)
	}
	return writeValues(out, values)
}

func (s *Stack) Load(in io.Reader) error {
	var values []string
	if err := readValues(in, &values); err != nil {
		return err
	}
	tmp := NewStack()
	for i := len(values) - 1; i >= 0; i-- {
		tmp.Insert(values[i])
	}
	*s = *tmp
	return nil
}

func (s *Stack) GetType() byte {
	return 'S'
}
