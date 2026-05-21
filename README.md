# gojo-compiler

<div align="center">
  <img src="https://media.tenor.com/P1U-kPikmIIAAAAC/satoru-gojo.gif" width="400" alt="Satoru Gojo"/>
</div>

![Language](https://img.shields.io/badge/Language-C99-blue.svg)
![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey.svg)
![License](https://img.shields.io/badge/License-MIT-green.svg)

> "They said CSS was not a real programming language. So I compiled it into a native Windows executable."

Welcome to the **gojo-compiler**. 

This project is a compiler written entirely in C99 that translates HTML and CSS files directly into standalone Windows native executables (.exe). It bypasses heavy browser engines like Electron or Chromium, relying solely on native Win32 API calls to render user interfaces.

## Demonstration
*[Screenshot coming soon]*

```bash
$ gojo app.html
[1/4] Lexing...     done
[2/4] Parsing...    done
[3/4] Generating C... done
[4/4] Compiling...  done
app.exe created
```

## How It Works

The compiler consists of four main stages built from scratch, without the use of external parser generators:

1. **Lexer:** Scans the HTML and CSS source code, discarding whitespace and emitting semantic tokens.
2. **Parser:** Constructs an Abstract Syntax Tree (AST) in C and resolves CSS properties into explicit mathematical values.
3. **Codegen:** Translates the AST into C code. Elements like `<h1>` and `<button>` are mapped directly to native Win32 controls.
4. **GCC:** Injects a modern Windows manifest for visual styles and invokes the GNU Compiler Collection to build the final executable.

For a deep dive into the internal mechanisms, refer to the [Architecture Documentation](docs/architecture.md).

## Supported Elements

| HTML Element | Win32 Equivalent |
|---|---|
| `<button>` | Modern Windows `BUTTON` |
| `<input type="text">` | Native `EDIT` field |
| `<input type="password">` | Password masked `EDIT` field |
| `<textarea>` | Multiline `EDIT` field with scroll |
| `<select>` | `COMBOBOX` |
| `<h1>`, `<h2>`, `<p>` | `STATIC` text using Segoe UI |
| `<div>` | Invisible alignment container |

*Basic flexbox layouts are supported. The engine calculates absolute X and Y positioning automatically.*

## Getting Started

**Prerequisites:** You must have **GCC** (via MinGW or MSYS2) installed on your Windows machine and available in your system PATH.

1. Clone this repository:
```bash
git clone https://github.com/joaopssx/gojo-compiler.git
cd gojo-compiler
```

2. Build the compiler:
```bash
.\build.bat
```

3. Compile a sample interface:
```bash
.\gojo.exe examples\calculator.html
.\calculator.exe
```

## Why "Gojo"?

In the *Jujutsu Kaisen* universe, Satoru Gojo is known for breaking the fundamental rules of his world. In software development, the established rule is that HTML and CSS are strictly markup and styling languages requiring a web engine. We decided to break that rule.

## Author
Developed by **João Pedro de Sena Santana** ([@joaopssx](https://github.com/joaopssx))

## License
This project is licensed under the **MIT License**.
