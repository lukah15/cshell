# cshell
A simple custom Linux shell written in C. 

Important note:  
This program is written for Slovenian users, so base language used is slovenian

Features:

- Built-in commands (file ops, process info, math, echo, etc.)
- Custom help command for built-in functions
- Tokenizer + detokenizer for parsing input/output
- Input/output redirection
- Background jobs
- External command execution via fork + execvp
- Error handlers & signal catchers (no zombies)

Instructions to run it locally:

1. clone repo
2. compile with: gcc -o shell shell.c
3. run: ./shell

