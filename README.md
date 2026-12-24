# AutoLang

A small language for describing how a car should react to its sensors, written in C++17. It finds mistakes and wrong types in a program, and then runs it step by step to show how every value changes. It never controls a real vehicle.

## Example

```
control brakeControl {
    float speed;
    bool brakePressed;
    bool warning;

    set warning false;
    if (brakePressed == true) {
        set speed (speed - 15.5);
        if (speed > 60) {
            set warning true;
        }
    }
}
```

Run it with a speed of 80 and the brake pressed:

```
control brakeControl
   4  float speed;                        speed: 80
   5  bool brakePressed;                  brakePressed: true
   6  bool warning;                       warning: no value
   8  set warning false;                  warning: no value -> false
   9  if (brakePressed == true) {         true == true is true
  10    set speed (speed - 15.5);         speed: 80 -> 64.5
  11    if (speed > 60) {                 64.5 > 60 is true
  12      set warning true;               warning: false -> true
  At the end: speed = 64.5, brakePressed = true, warning = true
```

The full language is described in [docs/LANGUAGE.md](docs/LANGUAGE.md).

## Run it

You need `make` and a C++17 compiler. The tests also need Python 3.

```bash
make
./build/autolang examples/brake.alang -r speed=80 brakePressed=true   # run it step by step
./build/autolang examples/brake.alang -t                              # check the types
./build/autolang examples/brake.alang -p                              # syntax tree
./build/autolang examples/brake.alang -s                              # tokens
make test
```

With Docker:

```bash
docker build -t autolang .
docker run autolang
```

## Stages

| Stage | Folder | What it does |
| --- | --- | --- |
| Lexer | `lexer/` | Splits the text into tokens |
| Parser | `parser/` | Checks the grammar and builds a syntax tree |
| Type checker | `typeChecker/` | Finds undeclared names and mixed types |
| Runner | `runner/` | Runs the program and shows every step |

## Tests

Python works out 400 random programs as an independent judge, and every change of a value must match. Other tests cover each kind of mistake and the problems that only show while a program runs. The build and tests also run on Linux, macOS and Windows after every push.

## Contributors

Priyanshu Kumar Sinha and Utkarsh Khare.

## Licence

See [LICENSE](LICENSE).
