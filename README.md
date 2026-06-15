Overview

OS Mini Shell Interpreter is a custom command-line shell developed in C using Windows API concepts. The project demonstrates fundamental Operating System concepts such as process creation, command interpretation, inter-process communication through pipes, file management, and basic shell utilities.

The shell provides an interactive terminal environment where users can execute built-in commands, launch external applications, perform file operations, and work with a simple text editor.

Features
File & Directory Operations:
  ls – List files and directories
  cd – Change current directory
  pwd – Display current working directory
  mkdir – Create directories
  touch – Create empty files
  rm – Delete files
  Date & Time Utilities
  date – Display current date
  time – Display current time
  cal – Display monthly calendar
Process Management:
  Execute external applications
  Background execution using &
Launch system applications such as:
  Notepad
  Calculator
  Explorer
  Command Prompt
  PowerShell
  Task Manager
Inter-Process Communication:
  Support for command piping using |
Built-in Text Editor:
  Create and edit text files
  Arrow key navigation
  Multi-line editing
  Save using Ctrl + S
  Exit using ESC
Help System:
  Comprehensive command reference
  Context-specific help topics
  Usage examples and suggestions
Sample Commands:
  ls
  pwd
  cd Desktop
  mkdir TestFolder
  touch notes.txt
  rm notes.txt
  date
  time
  cal
  notepad &
  ls | find txt
  help
  exit
Future Improvements:
  Command history support
  Tab auto-completion
  Input/output redirection (>, <)
  Multi-stage pipelines
  Better error handling
  Shell scripting support
Custom environment variables
