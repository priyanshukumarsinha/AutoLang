# AutoLang

A small language for describing how a car should react to its sensors, with a lexer, a parser and a type checker written in C++17. It never controls a real vehicle.

> **Status: in progress.** The build currently stops on a compiler warning in the type checker. The fix is planned next.

## Example

```
control brakeControl {
    float speed;
    bool brakePressed;

    set speed 90.0;
    set brakePressed true;

    if (brakePressed == true) {
        set speed (speed - 10.0);
    }
}
```

The full language is described in [docs/LANGUAGE.md](docs/LANGUAGE.md).

## Stages

| Stage | Folder | What it does |
| --- | --- | --- |
| Lexer | `lexer/` | Splits the text into tokens |
| Parser | `parser/` | Checks the grammar and builds a syntax tree |
| Type checker | `typeChecker/` | Finds undeclared names and mixed types |

## Run it

You need `make` and a C++17 compiler.

```bash
make
./build/autolangparser examples/example.alang -s   # tokens
./build/autolangparser examples/example.alang -p   # syntax tree
./build/autolangparser examples/example.alang -t   # type check
```

## Next

- Fix the build and add tests
- Run a program step by step and show how the values change

## Contributors

Priyanshu Kumar Sinha and Utkarsh Khare.

## Licence

See [LICENSE](LICENSE).
