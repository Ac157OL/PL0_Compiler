# PL0 Compiler (Web Version)

Fundamentally, this project is a hybrid compiler-web application. It parses, analyzes, and interprets code written in the educational PL/0 programming language, while exposing its abstract syntax and intermediate representation through an interactive modern web interface built on React.

## Project Essence & Operation

- **Objective**: To demystify the internal workings of a compiler (from Lexical and Syntax Analysis to Code Generation) for PL/0, making it observable via a web dashboard rather than standard CLI output.
- **Architecture**:
  - The compiler backend is written in C/C++, handling the recursive-descent parsing and generating the P-Code instruction set.
  - A middleware backend interfaces natively with the C compiler engine.
  - The frontend is served using a React/Vite development server where users input raw PL/0 source code, step through executions, and inspect stack memory blocks visibly.

## Build and Run
This project runs as a two-part web ecosystem.

1. **Start the C/C++ Compiler Core & Backend**:
   - `sh ./start.sh` (Initializes local servers linking the web inputs to the compiled C engine).

2. **Start the Frontend Dashboard**:
   - Install Vite dependencies: `cd webby/web && npm install`
   - Start UI: `npm run dev`

3. **Access**: Navigate to `http://localhost:5173/` in your browser.
