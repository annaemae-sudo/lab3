package storage

import (
	"bytes"
	"encoding/json"
	"errors"
	"io"
	"lab3/structures"
)

// Текстовый снимок содержит тип объекта, версию и данные.
type snapshot struct {
	Version int             `json:"version"`
	Type    string          `json:"type"`
	Data    json.RawMessage `json:"data"`
}

const maxFile = 64 * 1024 * 1024

func SaveText(object structures.IStructure, out io.Writer) error {
	var data bytes.Buffer
	if err := object.Save(&data); err != nil {
		return err
	}
	value := snapshot{
		Version: 1,
		Type:    string(object.GetType()),
		Data:    data.Bytes(),
	}
	encoder := json.NewEncoder(out)
	encoder.SetIndent("", "  ")
	return encoder.Encode(value)
}

func LoadText(object structures.IStructure, in io.Reader) error {
	data, err := io.ReadAll(io.LimitReader(in, maxFile+1))
	if err != nil {
		return err
	}
	if len(data) > maxFile {
		return errors.New("file too large")
	}
	var value snapshot
	if err := json.Unmarshal(data, &value); err != nil {
		return err
	}
	if value.Version != 1 {
		return errors.New("unsupported version")
	}
	if value.Type != string(object.GetType()) {
		return errors.New("wrong structure type")
	}
	return object.Load(bytes.NewReader(value.Data))
}
