package tests

import (
	"fmt"
	"hash/fnv"
	"io"
	"lab3/structures"
	"os"
	"strconv"
	"testing"

	"github.com/stretchr/testify/require"
)

// Перехват консольного вывода для проверки Execute и Print.
func output(t *testing.T, run func()) string {
	t.Helper()
	file, err := os.CreateTemp(t.TempDir(), "output")
	require.NoError(t, err)
	defer file.Close()
	old := os.Stdout
	defer func() { os.Stdout = old }()
	os.Stdout = file
	run()
	os.Stdout = old
	_, err = file.Seek(0, io.SeekStart)
	require.NoError(t, err)
	data, err := io.ReadAll(file)
	require.NoError(t, err)
	return string(data)
}

func command(s structures.IStructure, tokens ...string) {
	s.Execute(tokens[0], tokens)
}

func TestArrayOperations(t *testing.T) {
	a := structures.NewArray()
	require.Equal(t, 0, a.Length())
	require.Equal(t, "ERROR", a.Get(0))
	a.InsertEnd("first")
	a.InsertEnd("second")
	a.InsertAt(1, "middle")
	a.InsertAt(0, "head")
	a.InsertAt(4, "tail")
	require.Equal(t, 5, a.Length())
	require.Equal(t, "head", a.Get(0))
	require.Equal(t, "middle", a.Get(2))
	require.Equal(t, "tail", a.Get(4))
	a.Set(2, "changed")
	require.Equal(t, "changed", a.Get(2))
	a.RemoveAt(2)
	a.RemoveAt(3)
	require.Equal(t, 3, a.Length())
	require.Equal(t, "second", a.Get(2))
}

func TestArrayInvalidIndices(t *testing.T) {
	a := structures.NewArray()
	text := output(t, func() {
		a.InsertAt(-1, "bad")
		a.InsertAt(2, "bad")
		a.RemoveAt(-1)
		a.RemoveAt(0)
		a.Set(-1, "bad")
		a.Set(0, "bad")
	})
	require.Equal(t, "ERROR", a.Get(-1))
	require.Equal(t, 0, a.Length())
	require.Contains(t, text, "Index out of range")
}

func TestArrayCommands(t *testing.T) {
	a := structures.NewArray()
	text := output(t, func() {
		command(a, "MPUSH", "a", "x")
		command(a, "MPUSH", "a", "0", "y")
		command(a, "MSET", "a", "1", "z")
		command(a, "MGET", "a", "1")
		command(a, "MLEN", "a")
		command(a, "MDEL", "a", "0")
		a.Print()
		command(a, "MPUSH", "a")
		command(a, "MGET", "a")
		command(a, "MSET", "a")
		command(a, "MDEL", "a")
		command(a, "MPUSH", "a", "bad", "v")
		command(a, "MDEL", "a", "bad")
		command(a, "MGET", "a", "bad")
		command(a, "MSET", "a", "bad", "v")
	})
	require.Contains(t, text, "z\n2\n")
	require.Contains(t, text, "Array[1]: z")
	require.Contains(t, text, "missing")
	require.Equal(t, "z", a.Get(0))
}

type linkedList interface {
	structures.IStructure
	InsertHead(string)
	InsertTail(string)
	InsertAfter(string, string)
	InsertBefore(string, string)
	Remove(string)
	RemoveBefore(string)
	RemoveAfter(string)
	Get(int) string
	Contains(string) bool
}

func checkListOperations(t *testing.T, l linkedList) {
	t.Helper()
	require.Equal(t, "ERROR", l.Get(0))
	require.Equal(t, "ERROR", l.Get(-1))
	require.False(t, l.Contains("a"))
	l.InsertBefore("a", "b")
	l.InsertAfter("a", "b")
	l.Remove("a")
	l.RemoveBefore("a")
	l.RemoveAfter("a")
	l.InsertHead("b")
	l.InsertHead("a")
	l.InsertTail("d")
	l.InsertAfter("b", "c")
	l.InsertBefore("a", "head")
	l.InsertBefore("c", "extra")
	l.InsertBefore("missing", "no")
	l.InsertAfter("d", "tail")
	require.Equal(t, "head", l.Get(0))
	require.Equal(t, "c", l.Get(4))
	require.Equal(t, "tail", l.Get(6))
	require.False(t, l.Contains("no"))
	require.True(t, l.Contains("extra"))
	l.RemoveBefore("c")
	l.RemoveAfter("c")
	l.RemoveBefore("a")
	l.RemoveAfter("missing")
	l.RemoveBefore("missing")
	l.RemoveBefore("a")
	l.RemoveAfter("tail")
	l.Remove("tail")
	l.Remove("a")
	l.Remove("missing")
	require.Equal(t, "b", l.Get(0))
	require.Equal(t, "c", l.Get(1))
	require.Equal(t, "ERROR", l.Get(2))
	l.Remove("b")
	l.Remove("c")
	l.RemoveBefore("c")
	l.InsertTail("new")
	require.Equal(t, "new", l.Get(0))
}

func TestSListOperations(t *testing.T) {
	checkListOperations(t, structures.NewSList())
	l := structures.NewSList()
	l.InsertTail("a")
	l.InsertTail("b")
	require.Equal(t, []string{"a", "b"}, l.GetAllKeys())
	l.RemoveAfter("a")
	l.InsertAfter("a", "c")
	require.Equal(t, []string{"a", "c"}, l.GetAllKeys())
}

func TestDListOperations(t *testing.T) {
	checkListOperations(t, structures.NewDList())
	l := structures.NewDList()
	require.Equal(t, "", l.GetTail())
	l.InsertTail("a")
	l.InsertHead("b")
	require.Equal(t, "a", l.GetTail())
	l.RemoveAfter("b")
	require.Equal(t, "b", l.GetTail())
	l.Clear()
	require.Equal(t, "", l.GetTail())
	require.False(t, l.Contains("b"))
	l.InsertTail("x")
	require.Equal(t, "x", l.Get(0))
}

func checkListCommands(t *testing.T, l linkedList, prefix string) {
	t.Helper()
	text := output(t, func() {
		command(l, prefix+"PUSH", "l")
		command(l, prefix+"PUSH", "l", "HEAD", "a")
		command(l, prefix+"PUSH", "l", "TAIL", "b")
		command(l, prefix+"PUSH", "l", "AFTER", "a", "x")
		command(l, prefix+"PUSH", "l", "BEFORE", "b", "y")
		command(l, prefix+"DEL", "l", "AFTER", "a")
		command(l, prefix+"DEL", "l", "BEFORE", "b")
		command(l, prefix+"PUSH", "l", "AFTER", "b", "c")
		command(l, prefix+"DEL", "l", "c", "unused")
		command(l, prefix+"GET", "l", "1")
		command(l, prefix+"DEL", "l", "a")
		command(l, prefix+"GET", "l")
		command(l, prefix+"DEL", "l")
		command(l, prefix+"GET", "l", "bad")
		command(l, prefix+"PUSH", "l", "BEFORE", "b")
		command(l, prefix+"PUSH", "l", "AFTER", "b")
		l.Print()
	})
	require.Equal(t, "b", l.Get(0))
	require.Contains(t, text, "b\n")
	require.Contains(t, text, "missing")
}

func TestSListCommands(t *testing.T) {
	checkListCommands(t, structures.NewSList(), "F")
}

func TestDListCommands(t *testing.T) {
	checkListCommands(t, structures.NewDList(), "L")
}

func TestStackLIFO(t *testing.T) {
	s := structures.NewStack()
	require.Equal(t, "EMPTY", s.Remove())
	s.Insert("first")
	s.Insert("second")
	require.Equal(t, "second", s.Remove())
	require.Equal(t, "first", s.Remove())
	require.Equal(t, "EMPTY", s.Remove())
}

func TestQueueFIFO(t *testing.T) {
	q := structures.NewQueue()
	require.Equal(t, "EMPTY", q.Remove())
	q.Insert("first")
	q.Insert("second")
	require.Equal(t, "first", q.Remove())
	require.Equal(t, "second", q.Remove())
	q.Insert("third")
	require.Equal(t, "third", q.Remove())
	require.Equal(t, "EMPTY", q.Remove())
}

func checkLinearCommands(t *testing.T, s structures.IStructure, prefix string) {
	t.Helper()
	text := output(t, func() {
		command(s, prefix+"PUSH", "s")
		command(s, prefix+"PUSH", "s", "value")
		s.Print()
		command(s, prefix+"POP", "s")
		command(s, prefix+"POP", "s")
	})
	require.Contains(t, text, "missing")
	require.Contains(t, text, "value\nEMPTY\n")
}

func TestStackCommands(t *testing.T) {
	checkLinearCommands(t, structures.NewStack(), "S")
}

func TestQueueCommands(t *testing.T) {
	checkLinearCommands(t, structures.NewQueue(), "Q")
}

func TestCompleteTree(t *testing.T) {
	tree := structures.NewCompleteTree()
	require.True(t, tree.IsComplete())
	require.False(t, tree.Search(0))
	require.Empty(t, tree.Values())
	for i := 1; i <= 8; i++ {
		tree.Insert(i)
	}
	require.Equal(t, 8, tree.Length())
	require.Equal(t, []int{1, 2, 3, 4, 5, 6, 7, 8}, tree.Values())
	require.True(t, tree.IsComplete())
	require.True(t, tree.Search(8))
	require.True(t, tree.Search(3))
	require.False(t, tree.Search(123))
}

func TestTreeCommands(t *testing.T) {
	tree := structures.NewCompleteTree()
	text := output(t, func() {
		tree.Print()
		tree.PrintSnake()
		command(tree, "TGET", "t")
		command(tree, "TINSERT", "t")
		command(tree, "TINSERT", "t", "bad")
		command(tree, "TGET", "t", "bad")
		for i := 1; i <= 7; i++ {
			command(tree, "TINSERT", "t", strconv.Itoa(i))
		}
		command(tree, "TGET", "t", "5")
		command(tree, "TGET", "t", "999")
		command(tree, "TCHECK", "t")
	})
	require.Contains(t, text, "TRUE\nFALSE\nTRUE")
	snake := output(t, func() { command(tree, "TSNAKE", "t") })
	require.Equal(t, "1\n3 - 2\n4 - 5 - 6 - 7\n", snake)
	require.Equal(t, "Tree (levels): 1 2 3 4 5 6 7 \n", output(t, tree.Print))
}

type hashMap interface {
	structures.IStructure
	Put(string, string)
	Get(string) (string, bool)
	Remove(string) bool
	Contains(string) bool
	GetSize() int
	Clear()
}

func checkMap(t *testing.T, h hashMap) {
	t.Helper()
	require.False(t, h.Contains("missing"))
	_, ok := h.Get("missing")
	require.False(t, ok)
	require.False(t, h.Remove("missing"))
	h.Put("a", "1")
	h.Put("b", "2")
	h.Put("a", "new")
	h.Put("key: часть", "value with spaces")
	require.Equal(t, 3, h.GetSize())
	val, ok := h.Get("a")
	require.True(t, ok)
	require.Equal(t, "new", val)
	val, ok = h.Get("key: часть")
	require.True(t, ok)
	require.Equal(t, "value with spaces", val)
	require.True(t, h.Remove("b"))
	require.False(t, h.Contains("b"))
	require.False(t, h.Remove("b"))
	require.Equal(t, 2, h.GetSize())
	h.Clear()
	require.Equal(t, 0, h.GetSize())
	require.False(t, h.Contains("a"))
}

func TestChainingCollisions(t *testing.T) {
	checkMap(t, structures.NewHashMapChaining(2))
	h := structures.NewHashMapChaining(1)
	for i := 0; i < 30; i++ {
		h.Put(strconv.Itoa(i), "value")
	}
	require.Len(t, h.GetAllKeys(), 30)
	require.True(t, h.Remove("10"))
	require.True(t, h.Contains("9"))
	require.True(t, h.Contains("11"))
}

func TestCuckooResizeNoDataLoss(t *testing.T) {
	checkMap(t, structures.NewHashMapCuckoo(2))
	h := structures.NewHashMapCuckoo(1)
	for i := 0; i < 150; i++ {
		h.Put(fmt.Sprintf("k%d", i), strconv.Itoa(i))
	}
	require.Equal(t, 150, h.GetSize())
	require.Greater(t, h.GetCapacity(), 1)
	for i := 0; i < 150; i++ {
		val, ok := h.Get(fmt.Sprintf("k%d", i))
		require.True(t, ok)
		require.Equal(t, strconv.Itoa(i), val)
	}
	for i := 0; i < 150; i++ {
		require.True(t, h.Remove(fmt.Sprintf("k%d", i)))
	}
	require.Equal(t, 0, h.GetSize())
}

func TestCuckooCycle(t *testing.T) {
	const capacity = 8
	groups := make(map[[2]uint64][]string)
	var keys []string
	for i := 0; i < 1000; i++ {
		key := fmt.Sprintf("collision-%d", i)
		h := fnv.New64a()
		_, _ = h.Write([]byte(key))
		v := h.Sum64()
		indices := [2]uint64{v % capacity, (v/capacity + 1) % capacity}
		groups[indices] = append(groups[indices], key)
		if len(groups[indices]) == 3 {
			keys = groups[indices]
			break
		}
	}
	require.Len(t, keys, 3)
	table := structures.NewHashMapCuckoo(capacity)
	for i, key := range keys {
		table.Put(key, strconv.Itoa(i))
	}
	require.Equal(t, 3, table.GetSize())
	for i, key := range keys {
		val, ok := table.Get(key)
		require.True(t, ok)
		require.Equal(t, strconv.Itoa(i), val)
	}
	for _, key := range keys {
		require.True(t, table.Remove(key))
	}
	require.Equal(t, 0, table.GetSize())
}

func checkHashCommands(t *testing.T, h hashMap, prefix string) {
	t.Helper()
	text := output(t, func() {
		command(h, prefix+"_SET", "h", "x", "value")
		command(h, prefix+"_GET", "h", "x")
		command(h, prefix+"_GET", "h", "not")
		h.Print()
		command(h, prefix+"_DEL", "h", "x")
		command(h, prefix+"_DEL", "h", "x")
		command(h, prefix+"_SET", "h", "x", "y")
		command(h, prefix+"_CLEAR", "h")
		command(h, prefix+"_GET", "h")
		command(h, prefix+"_SET", "h")
		command(h, prefix+"_DEL", "h")
	})
	require.Contains(t, text, "value\nNOT_FOUND\n")
	require.Contains(t, text, "x=value")
	require.Contains(t, text, "TRUE\nFALSE\n")
	require.Equal(t, 0, h.GetSize())
}

func TestChainingCommands(t *testing.T) {
	checkHashCommands(t, structures.NewHashMapChaining(4), "H1")
}

func TestCuckooCommands(t *testing.T) {
	checkHashCommands(t, structures.NewHashMapCuckoo(4), "H2")
}

func TestDynamicHashResize(t *testing.T) {
	h := structures.NewHashTableDynamic()
	initial := h.GetCapacity()
	h.Add("кириллица")
	h.Add("кириллица")
	require.True(t, h.Contains("кириллица"))
	for i := 0; i < 70; i++ {
		h.Add(fmt.Sprintf("key-%d", i))
	}
	require.Equal(t, 71, h.GetSize())
	require.Greater(t, h.GetCapacity(), initial)
	for i := 0; i < 70; i++ {
		require.True(t, h.Contains(fmt.Sprintf("key-%d", i)))
	}
	h.Remove("кириллица")
	h.Remove("missing")
	require.False(t, h.Contains("кириллица"))
	require.Equal(t, 70, h.GetSize())
}

func TestDynamicHashCommands(t *testing.T) {
	h := structures.NewHashTableDynamic()
	text := output(t, func() {
		command(h, "DADD", "d")
		command(h, "DDEL", "d")
		command(h, "DGET", "d")
		command(h, "DADD", "d", "a")
		command(h, "DGET", "d", "a")
		h.Print()
		command(h, "DDEL", "d", "a")
		command(h, "DGET", "d", "a")
	})
	require.Contains(t, text, "TRUE\nHashTable")
	require.Contains(t, text, "FALSE\n")
}

func TestInterfaceType(t *testing.T) {
	objects := []structures.IStructure{
		structures.NewArray(), structures.NewSList(),
		structures.NewDList(), structures.NewStack(), structures.NewQueue(),
		structures.NewCompleteTree(), structures.NewHashMapChaining(),
		structures.NewHashMapCuckoo(), structures.NewHashTableDynamic(),
	}
	var types []byte
	for _, object := range objects {
		types = append(types, object.GetType())
	}
	require.Equal(t, "MFLSQTHCD", string(types))
}
