package tests

import (
	"bytes"
	"errors"
	"lab3/storage"
	"lab3/structures"
	"strings"
	"testing"

	"github.com/stretchr/testify/require"
)

// Снимок передаётся через буфер, как при сохранении в файл.
func restore(t *testing.T, from, to structures.IStructure) {
	t.Helper()
	var data bytes.Buffer
	require.NoError(t, storage.SaveText(from, &data))
	require.NoError(t, storage.LoadText(to, &data))
}

func TestTextArray(t *testing.T) {
	a, b := structures.NewArray(), structures.NewArray()
	a.InsertEnd("hello world")
	a.InsertEnd("")
	a.InsertEnd("a\x00b")
	b.InsertEnd("old")
	restore(t, a, b)
	require.Equal(t, 3, b.Length())
	require.Equal(t, "hello world", b.Get(0))
	require.Equal(t, "", b.Get(1))
	require.Equal(t, "a\x00b", b.Get(2))
}

func checkListRoundTrip(t *testing.T, a, b linkedList) {
	t.Helper()
	a.InsertTail("a b")
	a.InsertTail("строка")
	b.InsertHead("old")
	restore(t, a, b)
	require.Equal(t, "a b", b.Get(0))
	require.Equal(t, "строка", b.Get(1))
	require.False(t, b.Contains("old"))
}

func TestTextSList(t *testing.T) {
	checkListRoundTrip(t, structures.NewSList(), structures.NewSList())
}

func TestTextDList(t *testing.T) {
	checkListRoundTrip(t, structures.NewDList(), structures.NewDList())
}

func TestTextQueue(t *testing.T) {
	a, b := structures.NewQueue(), structures.NewQueue()
	a.Insert("a b")
	a.Insert("")
	b.Insert("old")
	restore(t, a, b)
	require.Equal(t, "a b", b.Remove())
	require.Equal(t, "", b.Remove())
	require.Equal(t, "EMPTY", b.Remove())
}

func TestTextStack(t *testing.T) {
	a, b := structures.NewStack(), structures.NewStack()
	a.Insert("bottom")
	a.Insert("top value")
	b.Insert("old")
	restore(t, a, b)
	require.Equal(t, "top value", b.Remove())
	require.Equal(t, "bottom", b.Remove())
	require.Equal(t, "EMPTY", b.Remove())
}

func TestTextTree(t *testing.T) {
	a, b := structures.NewCompleteTree(), structures.NewCompleteTree()
	a.Insert(-12)
	a.Insert(0)
	a.Insert(-2147483648)
	b.Insert(123)
	restore(t, a, b)
	require.Equal(t, a.Values(), b.Values())
	require.True(t, b.IsComplete())
	require.False(t, b.Search(123))
}

func checkMapRoundTrip(t *testing.T, a, b hashMap) {
	t.Helper()
	a.Put("a", "123")
	a.Put("ключ: 2", "строка с пробелами")
	a.Put("", "")
	b.Put("old", "old")
	restore(t, a, b)
	require.Equal(t, 3, b.GetSize())
	require.False(t, b.Contains("old"))
	val, ok := b.Get("ключ: 2")
	require.True(t, ok)
	require.Equal(t, "строка с пробелами", val)
	val, ok = b.Get("")
	require.True(t, ok)
	require.Equal(t, "", val)
	val, ok = b.Get("a")
	require.True(t, ok)
	require.Equal(t, "123", val)
}

func TestTextChaining(t *testing.T) {
	checkMapRoundTrip(t, structures.NewHashMapChaining(2), structures.NewHashMapChaining(1))
}

func TestTextCuckoo(t *testing.T) {
	checkMapRoundTrip(t, structures.NewHashMapCuckoo(2), structures.NewHashMapCuckoo(1))
}

func TestTextDynamicHash(t *testing.T) {
	a, b := structures.NewHashTableDynamic(), structures.NewHashTableDynamic()
	a.Add("a b")
	a.Add("кириллица")
	b.Add("old")
	restore(t, a, b)
	require.Equal(t, 2, b.GetSize())
	require.True(t, b.Contains("a b"))
	require.True(t, b.Contains("кириллица"))
	require.False(t, b.Contains("old"))
}

func TestEmptyText(t *testing.T) {
	a, b := structures.NewArray(), structures.NewArray()
	b.InsertEnd("old")
	var data bytes.Buffer
	require.NoError(t, storage.SaveText(a, &data))
	require.Contains(t, data.String(), `"type": "M"`)
	require.Contains(t, data.String(), `"data": []`)
	require.NoError(t, storage.LoadText(b, &data))
	require.Zero(t, b.Length())
}

func TestInvalidTextKeepsOldData(t *testing.T) {
	a := structures.NewArray()
	a.InsertEnd("original")
	inputs := []string{
		`bad!`,
		`{"version":2,"type":"M","data":[]}`,
		`{"version":1,"type":"S","data":["wrong"]}`,
		`{"version":1,"type":"M","data":null}`,
		`{"version":1,"type":"M","data":[123]}`,
		`{"version":1,"type":"M","data":["truncated"`,
	}
	for _, data := range inputs {
		require.Error(t, storage.LoadText(a, strings.NewReader(data)))
		require.Equal(t, 1, a.Length())
		require.Equal(t, "original", a.Get(0))
	}
	// Повреждённые payload всех типов должны возвращать ошибку.
	objects := []structures.IStructure{
		structures.NewSList(), structures.NewDList(), structures.NewStack(),
		structures.NewQueue(), structures.NewCompleteTree(),
		structures.NewHashMapChaining(), structures.NewHashMapCuckoo(),
		structures.NewHashTableDynamic(),
	}
	for _, object := range objects {
		require.Error(t, object.Load(strings.NewReader("!")))
	}
}

type badWriter struct{}

func (badWriter) Write([]byte) (int, error) {
	return 0, errors.New("write failed")
}

type badReader struct{}

func (badReader) Read([]byte) (int, error) {
	return 0, errors.New("read failed")
}

func TestIOErrors(t *testing.T) {
	a := structures.NewArray()
	require.Error(t, storage.SaveText(a, badWriter{}))
	require.Error(t, storage.LoadText(a, badReader{}))
	require.Error(t, a.Load(badReader{}))
}
