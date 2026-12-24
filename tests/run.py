"""Runs AutoLang on good, wrong and random programs. Usage: python3 tests/run.py [path to autolang]"""
import os, random, re, struct, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
PROGRAM = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, "build", "autolang")
FOLDER = tempfile.mkdtemp()
passed, failed = 0, 0


def check(name, is_right, detail=""):
    global passed, failed
    passed, failed = passed + bool(is_right), failed + (not is_right)
    print(("pass  " if is_right else "FAIL  ") + name + ("" if is_right else "\n" + str(detail)))


def run_file(path, *options):
    result = subprocess.run([PROGRAM, path, *options], capture_output=True, text=True, timeout=20)
    return result.returncode, result.stdout, result.stderr


def run_text(text, *options):
    path = os.path.join(FOLDER, "program.alang")
    with open(path, "w", encoding="utf-8") as file:
        file.write(text)
    return run_file(path, *options)


def block(body):
    return "control a {\n" + body + "\n}\n"


# 1. The sample programs
for folder in ("tests", "examples"):
    for name in sorted(os.listdir(os.path.join(ROOT, folder))):
        if name.endswith(".alang"):
            code, out, err = run_file(os.path.join(ROOT, folder, name), "-t")
            check(f"{folder}/{name}", code == (1 if name.startswith("bad_") else 0), out + err)

# 2. Every mistake has its own message
MISTAKES = [
    ("undeclared variable", block("set speed 1;"), "Line 2, Col 5: Undeclared variable speed"),
    ("undeclared name in a formula", block("int a;\nset a b;"), "Line 3, Col 7: Use of undeclared identifier 'b'"),
    ("declared twice", block("int a;\nfloat a;"), "Line 3, Col 7: Variable a already declared"),
    ("float into int", block("int a;\nset a 1.5;"), "expected int but found float"),
    ("bool into float", block("float a;\nset a true;"), "expected float but found bool"),
    ("maths on a bool", block("int a;\nset a (1 + true);"), "requires numeric operands"),
    ("bool compared with >", block("if (true > false) {\n}"), "Line 2, Col 1: Operator '>' requires numeric operands"),
    ("int compared with bool", block("if (1 == true) {\n}"), "Line 2, Col 1: Cannot compare int with bool"),
    ("number with two dots", block("float a;\nset a 1.2.3;"), "Invalid numeric literal 1.2.3"),
    ("number that is too large", block("int a;\nset a 99999999999;"), "Invalid numeric literal 99999999999"),
    ("unknown character", block("int a;\nset a 1 * 2;"), "Unknown character: *"),
    ("missing semicolon", block("int a"), "Expected token SEMICOLON"),
    ("missing closing brace", "control a {\nint b;", "Expected token RCURLYBRACE"),
    ("very deep brackets", block("int a;\nset a " + "(" * 5000 + "1" + ")" * 5000 + ";"), "nested too deeply"),
]
for name, text, message in MISTAKES:
    code, out, err = run_text(text, "-t")
    check("message for " + name, code == 1 and message in err, (code, err))

# 3. Problems that only show while it runs
RUNNING = [
    ("variable without a value", block("int a;\nint b;\nset b a;"), [], "Line 4: 'a' is read before it has a value"),
    ("int that grows too large", block("int a;\nset a 2147483647 + 1;"), [], "Line 3: 2147483648 does not fit in an int"),
    ("starting value of the wrong type", block("int a;"), ["a=fast"], "'fast' is not a value for 'a', which is of type int"),
    ("starting value for an unknown name", block("int a;"), ["b=1"], "'b' is not declared"),
]
for name, text, values, message in RUNNING:
    code, out, err = run_text(text, "-r", *values)
    check("stops at a " + name, code == 1 and message in err, (code, err))
check("wrong options show the usage", run_text(block("int a;"), "-x")[0] == 1 and run_text(block("int a;"), "-r", "a")[0] == 1)


# 4. Random programs. Python works out every value by itself, and the steps must agree
def to_float(number):
    return struct.unpack("f", struct.pack("f", number))[0]


def random_program(seed):
    rand = random.Random(seed)
    types = {f"v{i}": rand.choice(["int", "float", "bool"]) for i in range(rand.randint(2, 6))}
    types.update(count="int", speed="float", alert="bool")
    given = {}
    for name, kind in types.items():
        given[name] = {"int": rand.randint(-50, 50), "float": to_float(rand.randint(-400, 400) / 8), "bool": rand.random() < 0.5}[kind]
    values, lines, steps = dict(given), [f"    {kind} {name};" for name, kind in types.items()], []
    names = lambda *kinds: [name for name, kind in types.items() if kind in kinds]

    # each formula returns its text and its value
    def number(kinds, deep=0):
        if deep < 3 and rand.random() < 0.55:
            (a, x), (b, y), sign = number(kinds, deep + 1), number(kinds, deep + 1), rand.choice("+-")
            result = x + y if sign == "+" else x - y
            return f"({a} {sign} {b})", result if isinstance(result, int) else to_float(result)
        if rand.random() < 0.5:
            name = rand.choice(names(*kinds))
            return name, values[name]
        if "float" in kinds and rand.random() < 0.5:
            value = to_float(round(rand.uniform(0, 99), 2))
            return f"{value:.6g}" if "." in f"{value:.6g}" else f"{value:.1f}", value
        value = rand.randint(0, 99)
        return str(value), value

    def statements(indent, is_active):
        for _ in range(rand.randint(1, 4)):
            if indent < 4 and rand.random() < 0.35:
                (a, x), (b, y), sign = number(["int", "float"]), number(["int", "float"]), rand.choice([">", "=="])
                if rand.random() < 0.3:
                    b, y, sign = a, x, "=="
                lines.append("    " * indent + f"if ({a} {sign} {b}) {{")
                statements(indent + 1, is_active and (x > y if sign == ">" else x == y))
                lines.append("    " * indent + "}")
                continue
            name = rand.choice(list(types))
            if types[name] == "bool":
                text, value = rand.choice([("true", True), ("false", False), ("alert", values["alert"])])
            else:
                text, value = number(["int"] if types[name] == "int" else ["int", "float"])
                if types[name] == "float":
                    value = to_float(value)
            lines.append("    " * indent + f"set {name} {text};")
            if is_active:
                values[name] = value
                steps.append((len(lines) + 1, name, value))

    statements(1, True)
    return "control a {\n" + "\n".join(lines) + "\n}\n", given, steps, values


def read(text, kind):
    return text == "true" if kind is bool else kind(text) if kind is int else to_float(float(text))


wrong = []
total_steps = 0
for seed in range(400):
    text, given, steps, values = random_program(seed)
    options = [f"{name}={str(value).lower() if isinstance(value, bool) else repr(value)}" for name, value in given.items()]
    code, out, err = run_text(text, "-r", *options)
    found = re.findall(r"^ *(\d+)  .*  (\w+): \S+ -> (\S+)$", out, re.M)
    same = code == 0 and len(found) == len(steps) and all(
        int(line) == want[0] and name == want[1] and read(value, type(want[2])) == want[2]
        for (line, name, value), want in zip(found, steps))
    end = dict(re.findall(r"(\w+) = ([^,\s]+)", out[out.rfind("At the end:"):]))
    same = same and all(read(end[name], type(value)) == value for name, value in values.items())
    total_steps += len(steps)
    if not same:
        wrong.append((seed, text, given, steps, out, err))
check(f"400 random programs, {total_steps} changes, all equal to Python's answers", not wrong, wrong[:1])

print(f"\n{passed} passed, {failed} failed")
sys.exit(failed > 0)
