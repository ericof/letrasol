---
myst:
  html_meta:
    description: "How to play LETRASOL: find the hidden five-letter word in six guesses, read the coloured tiles, and use the keys."
---

# How to play

Find the hidden five-letter word in six guesses. The pictures here are of the MSX2 version. The MSX1 version plays the same, and [the two versions](#the-two-versions) says where they differ.

```{image} ../_static/screens/round.gif
:alt: A round in English: CRANE, SLOTH and PIVOT, then PLATE wins.
:class: pixel
:width: 640px
```

## Choose a language

The title screen offers English, Portuguese and Spanish. Press **1**, **2** or **3**, or move with the **arrow keys** and press **Enter**. Each language has its own words.

## Guess

Type a five-letter word and press **Enter**. **Backspace** deletes a letter.

Accented keys type the plain letter: `Á` counts as `A`. In Spanish, **Ñ** is a letter of its own, with its own key on the screen.

## Read the tiles

After each guess, every letter turns into a coloured tile:

`A`{.ls-tile .green} **Green**
: The letter is in the word, in this place.

`A`{.ls-tile .yellow} **Yellow**
: The letter is in the word, in another place.

`A`{.ls-tile .grey} **Grey**
: The letter is not in the word.

Each letter of the hidden word counts once. If you guess a word with two `E`s and the hidden word has one, only one of them lights up.

The keyboard under the board keeps the best colour each letter has had, so you can see at a glance what is left to try.

::::{grid} 1 1 2 2
:gutter: 3

:::{grid-item}
```{image} ../_static/screens/game.png
:alt: Three guesses in English, with green, yellow and grey tiles, and the keyboard below.
:class: pixel
```
:::

:::{grid-item}
```{image} ../_static/screens/game-es.png
:alt: A round in Spanish, with the Ñ key on the keyboard.
:class: pixel
```
:::

::::

## Win or lose

Find the word and the sun shines: the game shows your wins and your current streak. Run out of guesses and night falls, and the game tells you the word.

Press **Enter** for a new word, or **Esc** to go back to the title.

::::{grid} 1 1 2 2
:gutter: 3

:::{grid-item}
```{image} ../_static/screens/win.png
:alt: A won round: WELL DONE!, with the wins and the streak.
:class: pixel
```
:::

:::{grid-item}
```{image} ../_static/screens/lose.png
:alt: A lost round in Portuguese at night: QUASE!, and the word was FEIRA.
:class: pixel
```
:::

::::

## Keys

| Key | What it does |
|---|---|
| **1**, **2**, **3** | Choose English, Portuguese or Spanish, on the title |
| **Arrows**, then **Enter** | Choose on the title, including the **F1** and **F2** buttons |
| **A** to **Z**, **Ñ** | Type a letter |
| **Enter** | Send the guess, or start a new word |
| **Backspace** | Delete a letter |
| **Esc** | Back to the title |
| **F1** | Music on or off |
| **F2** | How to play and the credits, from the title (MSX2) |
| **Arrows**, then **Space** | Choose a key on the on-screen keyboard (MSX1) |

## Music

A medley of themes from Antonio Vivaldi's *The Four Seasons* plays during the game, arranged for the MSX's sound chip. **F1** turns it off and on, on any screen.

```{image} ../_static/screens/about.png
:alt: The About page, opened with F2: how to play and the credits.
:class: pixel
:width: 480px
```

## The two versions

| | MSX2 | MSX1 |
|---|---|---|
| Wins and streak | Kept while the computer stays on | Saved on the disk, for each language |
| Joystick | Not used | Plays the whole game, in either port |
| About page, with **F2** | Yes | No |
| **F1**, music | Has a button on the title | Works, without a button |

On the MSX1, the joystick moves on the title and over the on-screen keyboard, the first button presses a key, and the second deletes a letter. Its screens look like this:

::::{grid} 1 1 2 2
:gutter: 3

:::{grid-item}
```{image} ../_static/screens/msx1-win.png
:alt: A won round on the MSX1, with confetti.
:class: pixel
```
:::

:::{grid-item}
```{image} ../_static/screens/msx1-lose.png
:alt: A lost round in Portuguese on the MSX1, at night.
:class: pixel
```
:::

::::

## The words

The word lists are short starter lists for now, so the game takes any five letters as a guess. See [Words](../words.md) to add a full dictionary.
