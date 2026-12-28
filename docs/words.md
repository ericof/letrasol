# Words

Each language has a folder in `data/words/`:

| File | Purpose |
|---|---|
| `answers.txt` | Words the game can pick. Required |
| `accepted.txt` | Every word the player may type. Optional |

Separate words with spaces or new lines; `#` starts a comment. Accents are removed, so `lápis` becomes `LAPIS`. Ñ is kept, because it is a letter of its own.

**Without `accepted.txt`, the game takes any five letters.** With it, other guesses show "unknown word". Answers are always accepted, so they need not be repeated.

The included answers are starter lists of 116 to 136 words, written for this project. Have a native speaker review them before a release.

## Adding a full list

1. Find a list whose licence lets you redistribute it. Do not copy Wordle's own lists.
2. Filter it to five-letter words:

   ```sh
   python3 tools/words.py source.txt > data/words/pt/accepted.txt
   ```

3. Run `make assets` and `make run`.
4. Record the source and its licence in the README.

The filter reads plain lists and Hunspell `.dic` files. A `.dic` file holds mostly base forms, so plurals and verb forms will be missing. For Portuguese and Spanish, use a list with the forms already expanded.

## How words are stored

Each word is a base-27 number in 3 bytes, high byte first. Lists are sorted, so finding a word among 13,000 takes at most 14 reads. A segment holds 2730 words and its last 2 bytes are unused, so no word is split between segments.
