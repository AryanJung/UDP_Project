# Multi-Client Todo List Server (C)

This is a terminal-based **Todo List Server** built in **C** using **TCP sockets** and **pthreads**. Each client connects via terminal, enters their username, and manages a personal todo list.

## Features

- Multi-client support using threads
- Separate todo list per user
- Optional **reminder date** support when adding tasks (`yyyy/mm/dd`)
- Commands:
  - `ADD <task> <optional_date>` – Add a new task (with optional due date)
  - `LIST` – Show all tasks
  - `DELETE <task_number>` – Delete a task
  - `EXIT` – Disconnect
- Server prints each user's current list to terminal

---

## How to Run

### 1. Compile the server and client

gcc todo_server.c -o server -lpthread
gcc todo_client.c -o client

