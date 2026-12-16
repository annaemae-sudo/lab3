package structures

import (
	"encoding/json"
	"errors"
	"io"
)

// Каждый класс хранит состояние в JSON-массиве. Декодирование завершается
// до изменения объекта, поэтому неверные данные не уничтожают старые значения.
const maxSnapshot = 64 * 1024 * 1024
const maxElements = 1000000

func writeValues[T any](out io.Writer, values []T) error {
	if len(values) > maxElements {
		return errors.New("too many elements")
	}
	if values == nil {
		values = []T{}
	}
	return json.NewEncoder(out).Encode(values)
}

func readValues[T any](in io.Reader, values *[]T) error {
	data, err := io.ReadAll(io.LimitReader(in, maxSnapshot+1))
	if err != nil {
		return err
	}
	if len(data) > maxSnapshot {
		return errors.New("snapshot too large")
	}
	var decoded []T
	if err := json.Unmarshal(data, &decoded); err != nil {
		return err
	}
	if decoded == nil {
		return errors.New("expected JSON array")
	}
	if len(decoded) > maxElements {
		return errors.New("too many elements")
	}
	*values = decoded
	return nil
}
