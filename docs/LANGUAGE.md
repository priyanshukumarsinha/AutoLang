# **AutoLang: language guide**

**Overview:**
AutoLang is a small language for describing how a car should react to its sensors. A program is checked for mistakes and wrong types, and can then be run step by step on a computer. It is a learning project and is not meant for a real vehicle.

---

### **1. Lexical Elements**

#### **1.1 Character Set**

AutoLang uses the standard ASCII character set:

* Letters: `A–Z`, `a–z`
* Digits: `0–9`
* Symbols: `+`, `-`, `>`, `==`, `;`, `(`, `)`, `{`, `}`, `_`
* Whitespace: space, tab, newline

---

#### **1.2 Tokens**

A program in AutoLang is composed of the following token types:

1. **Keywords**
   Reserved words with predefined meanings.

   ```
   control, set, if
   ```
2. **Data Types**

   ```
   int, float, bool
   ```
3. **Identifiers**
   User-defined names for variables or control blocks.

   * Must start with a letter (A–Z or a–z) or an underscore
   * Can contain letters, digits, and underscores (`_`)
   * Examples: `speed`, `engine_temp`, `controlLoop1`
4. **Literals**

   * **Integer literals**: sequences of digits (e.g., `100`)
   * **Float literals**: digits with a decimal point (e.g., `45.7`)
   * **Boolean literals**: `true`, `false`
5. **Operators**

   * **Arithmetic:** `+`, `-`
   * **Comparison:** `>`, `==`
   * There is no `=` operator. Values are assigned with the `set` keyword.
6. **Delimiters and Punctuation**

   * Semicolon (`;`) terminates statements
   * Parentheses `(`, `)` for grouping or conditions
   * Braces `{`, `}` for control blocks

---

### **2. Syntax and Structure**

#### **2.1 Program Structure**

An AutoLang program consists of one or more `control` blocks, each defining a specific control logic unit.

**Example:**

```autolang
control speedControl {
    float speed;
    set speed 60.5;
    if (speed > 40.0) {
        set speed (speed - 5.0);
    }
}
```

---

#### **2.2 Variable Declarations**

Variables must be **declared with a type** before use.

**Syntax:**

```
<type> <identifier> ;
```

**Examples:**

```autolang
int rpm;
float speed;
bool engineOn;
```

---

#### **2.3 Assignment Statements**

The `set` keyword is used to assign values to variables.

**Syntax:**

```
set <identifier> <expression> ;
```

**Examples:**

```autolang
set speed 80.0;
set rpm 3000;
```

---

#### **2.4 Expressions**

Expressions can include:

* Literals
* Identifiers
* Arithmetic operators (`+`, `-`)
* Brackets, to group a calculation

**Examples:**

```autolang
speed + 10.0
(rpm + 200) - 50
```

---

#### **2.5 Conditional Statements**

`if` is used for conditional control flow. A condition compares two expressions with `>` or `==`. A `bool` on its own is not a condition, so write `alert == true`.

**Syntax:**

```
if (<condition>) {
    <statements>
}
```

**Example:**

```autolang
if (speed > 100.0) {
    set speed (speed - 10.0);
}
```

---

### **3. Rules**

* **Types:** `+`, `-` and `>` need numbers. An `int` can be stored in a `float`, but not the other way round. `==` compares two numbers or two bools.
* **Names:** Every control block has its own variables. A name can be declared once in a block, also inside an `if`.
* **Values:** A variable has no value until it is set or given a starting value. Reading it before that stops the program with a message.
* **Limits:** An `int` that grows beyond 2147483647 stops the program. A `float` keeps about 7 digits.
* **Order:** Control blocks run one after the other, from top to bottom. There are no loops.
* **Comments:** `#` starts a comment that ends with the line.

---

### **4. Example Program**

```autolang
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

---

### **5. Summary Table**

| Category        | Elements                            |
| --------------- | ----------------------------------- |
| **Types**       | `int`, `float`, `bool`              |
| **Keywords**    | `control`, `set`, `if`              |
| **Operators**   | `+`, `-`, `>`, `==`                 |
| **Delimiters**  | `{`, `}`, `(`, `)`, `;`             |
| **Identifiers** | User-defined (letters, digits, `_`) |
| **Literals**    | Integers, floats, booleans          |
