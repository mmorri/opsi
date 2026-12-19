# Opsididitaain · Opsi

Opsi makes an offline handoff from Claude to any assistant that accepts pasted text or Markdown. It works with files you already have. It cannot recover a locked account, restore a provider's native sidebar, or transfer server-side memory automatically.

## Terminal quick start

Run `opsi` for help. These commands work without a display.

```sh
opsi inspect export.zip
opsi export export.zip
opsi export export.zip memories.md ./skills -o backup.zip --only chats,memories,skills,projects
opsi inspect export.zip --json
```

Inspect counts available data without saving anything. Export writes Opsi.zip in your current directory unless you supply `-o`. It refuses to replace an existing file. Omit `--only` to include every category, including account details and other files. Use `--json` for scripts. Unzip locally and read START.md.

## Desktop workflow

Run `opsi open` or use the launcher.

![Opsi import screen](screenshot.png)

1. While signed in, [request your export](https://support.claude.com/en/articles/9450526-export-your-claude-data) under Settings → Privacy. Keep the downloaded ZIP somewhere private. Repeat regularly so you have a recent copy.
2. Drop the ZIP onto Opsi. Add separate memories as memories.md, memory.txt or memories.json. Add project records as projects.json and skills as folders containing SKILL.md or as ZIP or .skill archives. Include supporting files yourself if the export omits them.
3. Review the counts. Opsi recognizes Claude chat_messages and messages arrays. Memories and projects are counted by record or document, skills by file. Other files are off by default in the window. Enable them for a complete archive including unrecognized files and potential account details. The command line includes all categories.
4. Create a ZIP with a fresh name on a local filesystem supporting hard links. Unzip it privately. START.md contains a starter prompt. index.json matches numbered Markdown files to titles or excerpts and original source paths. Open just the context you want to share. Paste or attach it in a new conversation. For long chats, split the text to fit the model's context window.
5. For skills, review the instructions and all code inside Originals/Skills. Adapt dependencies and tool names to the new environment. Opsi never runs imported scripts.

## Boundaries

The archive is unencrypted. Back it up securely. Selected source files retain all their contents, even metadata that the Markdown omits. Paths are sanitized and grouped by source number. Folder scans skip hidden entries, reject symbolic links and leave nested archives intact. Top-level ZIP files are read in memory. Limit each batch to 512 MiB uncompressed and 20,000 files. Use trusted data only. Linked artifacts may require access to the original account.

## Keyboard

| Key | Action |
| --- | --- |
| Ctrl+O | Add files |
| Ctrl+D | Add folder |
| Space | Choose files, create ZIP or open the output folder |
| ? | Guide |
| Q | Quit |

## Build and run

Requires CMake, C++17, Qt 6 Quick, Controls, SVG, D-Bus, Test, a desktop file chooser portal and Python 3.10+ with its standard library.

```sh
bin/test
cmake --install build --prefix ~/.local
opsi
opsi pack backup.zip export.zip memories.md ./skills --json
```

The CLI prints a success object to stdout and reports errors on stderr with exit code 1. Tests use synthetic data and an offscreen Qt window.

## License

Original Opsi work is covered by the [MIT + NO CLAUDE License (MITNC-1.0)](LICENSE).
The Omarchy starter files retain their MIT license, reproduced in [LICENSE](LICENSE).
