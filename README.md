# Help_Snip

A fast, lightweight C++20 CLI snippet manager to save and search your frequently used terminal commands.

## Usage

```bash
hsnip add "git init"
hsnip list
hsnip list git
hsnip del "git init"

hsnip --help
hsnip --version
hsnip --dumpversion
hsnip --license
```

Saved snippets are stored in C:/Help_Industries/Help_Snip/data/snippets.txt on Windows and ~/.local/share/Help_Industries/Help_Snip/data/snippets.txt on Linux.

## Commands

- `hsnip add <snippet>`  Add a snippet to the list 
- `hsnip del <snippet>`  Delete an exact snippet
- `hsnip list`           List all saved snippets 
- `hsnip list <keyword>` List all saved snippets containing `<keyword>` 
- `hsnip clear`          Clears all snippets
- `hsnip clear <keyword>`Clears all snippets containing `<keyword>` 

## Build

### Requirements
- C++20 compiler

### HelpMake
```bash
hm -b
```

### Manual
```bash
g++ -std=c++20 -Iinclude src/*.cpp -o hsnip.exe
```

## License
MIT License. See `LICENSE` for details.