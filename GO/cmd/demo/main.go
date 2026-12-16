package main

import (
	"fmt"
	"log"
	"os"

	"lab3/storage"
	"lab3/structures"
)

func main() {
	s := structures.NewStack()
	s.Insert("hello world")
	s.Insert("42")
	file, err := os.Create("example_stack.json")
	if err != nil {
		log.Fatal(err)
	}
	err = storage.SaveText(s, file)
	closeErr := file.Close()
	if err != nil {
		log.Fatal(err)
	}
	if closeErr != nil {
		log.Fatal(closeErr)
	}
	fmt.Println("Removed:", s.Remove())
	file, err = os.Open("example_stack.json")
	if err != nil {
		log.Fatal(err)
	}
	defer file.Close()
	if err := storage.LoadText(s, file); err != nil {
		log.Fatal(err)
	}
	s.Print()
}
