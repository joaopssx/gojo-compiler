# Architecture Overview

The Gojo Compiler acts as a static transpiler and native compiler rather than a traditional web engine. Below is the detailed breakdown of how raw HTML is transformed into a native Win32 executable.

## 1. Lexical Analysis (lexer.c)
The Lexer is implemented as a strict state machine. Unlike standard web browsers that attempt to salvage malformed HTML, our lexer scans the input string character by character to identify tag boundaries, inline CSS properties, and text nodes. The output is a linear array of token structures representing the document.

## 2. Parsing and AST Generation (parser.c)
The compiler utilizes Recursive Descent Parsing. Upon encountering an opening tag, the parser allocates an `ASTNode`. For non-self-closing tags, it recursively processes child nodes until the corresponding closing tag is found.

Simultaneously, `style` attributes are parsed and mapped into a `CSSStyle` structure. This handles the conversion of pixel dimensions and parses CSS hexadecimal color strings (e.g., `#FF0000`) into the standard Windows `COLORREF` format.

## 3. Win32 Layout Engine (mappings.h)
The traditional Win32 API does not support relative positioning or flexbox models; it strictly requires absolute coordinates (X, Y) and dimensions. 

To bridge this gap, the layout engine executes a Depth-First Search (DFS) algorithm over the AST. It stacks elements mathematically: if a container uses `display: block`, it accumulates the heights of its children and shifts subsequent elements downward. For `display: flex`, elements are aligned horizontally. The engine automatically handles spacing and standard margins.

## 4. Code Generation and Compilation (codegen.c)
During the final stage, the compiler traverses the calculated AST and generates raw C code:
- Valid nodes generate `CreateWindowEx()` statements.
- Background and text colors are injected into the native message loop (`WndProc`) by handling `WM_CTLCOLORSTATIC` and `WM_CTLCOLORBTN` events.
- Font instantiation is optimized. Redundant font sizes and weights are grouped, ensuring that `CreateFont` is only called once per unique font requirement (e.g., Segoe UI).
- Finally, the compiler generates a Windows visual styles `.manifest` file to modernize the application's appearance and invokes `gcc` as a subprocess to build the final binary.
